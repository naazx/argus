#include "LivePage.h"

#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSlider>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "argus/datetime.h"
#include "argus/errors.h"
#include "argus/money.h"

namespace {

constexpr int kMaxFeedItems = 500; // старі тривоги видаляються, щоб список не ріс без кінця

} // namespace

LivePage::LivePage(QWidget* parent)
    : QWidget(parent)
{
    auto* intro = new QLabel("Транзакції надходять по одній у порядку часу. Правила бачать лише те, що вже "
                             "відбулось, а про кожну підозрілу операцію аналізатор одразу повідомляє вікну.",
        this);
    intro->setWordWrap(true);

    startButton_ = new QPushButton("Старт", this);
    restartButton_ = new QPushButton("Спочатку", this);
    connect(startButton_, &QPushButton::clicked, this, &LivePage::toggleRunning);
    connect(restartButton_, &QPushButton::clicked, this, &LivePage::restart);

    // QSlider — повзунок; тут — скільки транзакцій за секунду.
    speed_ = new QSlider(Qt::Horizontal, this);
    speed_->setRange(1, 200);
    speed_->setValue(20);
    speed_->setMaximumWidth(220);
    speedLabel_ = new QLabel(this);
    connect(speed_, &QSlider::valueChanged, this, &LivePage::updateSpeed);

    progress_ = new QProgressBar(this);
    progress_->setFormat("%v з %m"); // %v — поточне значення, %m — максимум

    counters_ = new QLabel(this);

    // QListWidget — простий список рядків, як QTableWidget для таблиць: сам зберігає елементи.
    feed_ = new QListWidget(this);

    // QTimer випускає сигнал timeout через рівні проміжки часу. Таймер не блокує вікно: між
    // сигналами цикл подій спокійно обробляє кліки й перемальовування.
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &LivePage::step);

    auto* controls = new QHBoxLayout();
    controls->addWidget(startButton_);
    controls->addWidget(restartButton_);
    controls->addSpacing(16);
    controls->addWidget(new QLabel("Швидкість:", this));
    controls->addWidget(speed_);
    controls->addWidget(speedLabel_);
    controls->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(intro);
    layout->addLayout(controls);
    layout->addWidget(progress_);
    layout->addWidget(counters_);
    layout->addWidget(new QLabel("Тривоги (нові зверху):", this));
    layout->addWidget(feed_, 1);

    updateSpeed();
    setSource(nullptr, argus::RuleSettings());
}

void LivePage::setSource(const argus::TransactionSet* data, const argus::RuleSettings& settings)
{
    stop();
    data_ = data;
    settings_ = settings;
    analyzer_.reset(); // новий аналізатор буде створено при старті з новими правилами
    next_ = 0;
    alerts_ = 0;
    feed_->clear();
    progress_->setRange(0, data_ ? static_cast<int>(data_->transactionCount()) : 0);
    progress_->setValue(0);
    startButton_->setEnabled(data_ != nullptr && data_->transactionCount() > 0);
    restartButton_->setEnabled(false);
    updateCounters();
}

void LivePage::toggleRunning()
{
    if (timer_->isActive()) {
        stop();
        return;
    }
    if (!analyzer_) {
        try {
            analyzer_ = std::make_unique<argus::Analyzer>(argus::RuleFactory().create(settings_));
            // Підписуємось: тепер Analyzer викликатиме наш onTransactionAnalyzed. Відписуватись
            // не треба: аналізатор належить сторінці і знищується раніше за неї саму.
            analyzer_->subscribe(this);
            analyzer_->start(*data_);
        } catch (const argus::ArgusError& error) {
            analyzer_.reset();
            QMessageBox::critical(this, "Не вдалося почати", fromStd(error.what()));
            return;
        }
    }
    timer_->start();
    startButton_->setText("Пауза");
    restartButton_->setEnabled(true);
}

void LivePage::restart()
{
    setSource(data_, settings_);
}

void LivePage::step()
{
    if (data_ == nullptr || next_ >= data_->transactionCount()) {
        stop();
        startButton_->setEnabled(false); // усе проаналізовано; «Спочатку» почне заново
        return;
    }
    try {
        // feed сам повідомить спостерігачів, тобто нас, — onTransactionAnalyzed оновить вікно.
        analyzer_->feed(data_->transactions()[next_]);
        ++next_;
    } catch (const argus::ArgusError& error) {
        stop();
        QMessageBox::critical(this, "Помилка аналізу", fromStd(error.what()));
    }
}

void LivePage::onTransactionAnalyzed(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings)
{
    // Звіт аналізатор оновлює ДО того, як повідомити спостерігачів, тож тут він уже враховує
    // цю транзакцію.
    progress_->setValue(static_cast<int>(analyzer_->liveReport().analyzedCount()));
    if (!findings.empty()) {
        ++alerts_;
        QStringList reasons;
        for (const argus::Finding& finding : findings)
            reasons << fromStd(finding.ruleName + ": " + finding.reason);

        auto* item = new QListWidgetItem(QString("%1  %2  %3 → %4  %5 ₴\n    %6")
                                             .arg(fromStd(argus::formatTimestamp(transaction.timestamp())),
                                                 fromStd(transaction.id()),
                                                 transaction.from().empty() ? "—" : fromStd(transaction.from()),
                                                 transaction.to().empty() ? "—" : fromStd(transaction.to()),
                                                 fromStd(argus::formatMoney(transaction.amount())),
                                                 reasons.join("\n    ")));
        item->setBackground(QColor(255, 59, 48, 60));
        feed_->insertItem(0, item); // список стає власником item
        if (feed_->count() > kMaxFeedItems)
            delete feed_->takeItem(feed_->count() - 1); // takeItem віддає власність назад — видаляємо самі
    }
    updateCounters();
}

void LivePage::updateSpeed()
{
    const int perSecond = speed_->value();
    timer_->setInterval(1'000 / perSecond); // мілісекунд між транзакціями
    speedLabel_->setText(QString("%1 за секунду").arg(perSecond));
}

void LivePage::updateCounters()
{
    if (data_ == nullptr) {
        counters_->setText("Відкрийте або згенеруйте дані, щоб запустити живий режим.");
        return;
    }
    const std::size_t analyzed = analyzer_ ? analyzer_->liveReport().analyzedCount() : 0;
    counters_->setText(QString("Проаналізовано: %1 з %2 · тривог: %3")
                           .arg(analyzed)
                           .arg(data_->transactionCount())
                           .arg(alerts_));
}

void LivePage::stop()
{
    timer_->stop();
    startButton_->setText("Старт");
}
