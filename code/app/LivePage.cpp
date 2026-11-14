#include "LivePage.h"

#include <QColor>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

#include "AlertCard.h"
#include "DisplayText.h"
#include "argus/datetime.h"
#include "argus/errors.h"
#include "argus/money.h"

namespace {

constexpr int kMaxFeedItems = 200;

} // namespace

LivePage::LivePage(QWidget* parent)
    : QWidget(parent)
{
    auto* intro = new QLabel("Транзакції надходять по одній у порядку часу. Правила бачать лише те, що вже "
                             "відбулось, а про кожну підозрілу операцію аналізатор одразу повідомляє вікну.",
        this);
    intro->setWordWrap(true);
    intro->setProperty("role", "muted");

    startButton_ = new QPushButton("Старт", this);
    startButton_->setProperty("variant", "primary");
    startButton_->setCursor(Qt::PointingHandCursor);
    startButton_->setMinimumWidth(110);
    restartButton_ = new QPushButton("Спочатку", this);
    restartButton_->setCursor(Qt::PointingHandCursor);
    connect(startButton_, &QPushButton::clicked, this, &LivePage::toggleRunning);
    connect(restartButton_, &QPushButton::clicked, this, &LivePage::restart);

    speed_ = new QSlider(Qt::Horizontal, this);
    speed_->setRange(1, 200);
    speed_->setValue(20);
    speed_->setMaximumWidth(220);
    speedLabel_ = new QLabel(this);
    connect(speed_, &QSlider::valueChanged, this, &LivePage::updateSpeed);

    progress_ = new QProgressBar(this);
    progress_->setTextVisible(false);

    counters_ = new QLabel(this);
    QFont numbers = counters_->font();
    numbers.setFeature(QFont::Tag("tnum"), 1);
    counters_->setFont(numbers);

    auto* feedContent = new QWidget();
    feedContent->setObjectName("feedContent");
    feedLayout_ = new QVBoxLayout(feedContent);
    feedLayout_->setContentsMargins(8, 8, 8, 8);
    feedLayout_->setSpacing(6);
    emptyState_ = new QLabel("Тривог поки немає. Натисніть «Старт», і підозрілі операції з'являться тут.", feedContent);
    emptyState_->setObjectName("emptyState");
    emptyState_->setAlignment(Qt::AlignCenter);
    emptyState_->setMinimumHeight(80);
    feedLayout_->addWidget(emptyState_);
    feedLayout_->addStretch();

    feed_ = new QScrollArea(this);
    feed_->setObjectName("feed");
    feed_->setWidget(feedContent);
    feed_->setWidgetResizable(true);
    feed_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &LivePage::step);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(8);
    controls->addWidget(startButton_);
    controls->addWidget(restartButton_);
    controls->addSpacing(24);
    auto* speedCaption = new QLabel("Швидкість", this);
    speedCaption->setProperty("role", "muted");
    controls->addWidget(speedCaption);
    controls->addWidget(speed_);
    controls->addWidget(speedLabel_);
    controls->addStretch();
    controls->addWidget(counters_);

    auto* feedTitle = new QLabel("Тривоги — нові зверху", this);
    feedTitle->setProperty("role", "heading");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    layout->addWidget(intro);
    layout->addLayout(controls);
    layout->addWidget(progress_);
    layout->addSpacing(4);
    layout->addWidget(feedTitle);
    layout->addWidget(feed_, 1);

    updateSpeed();
    setSource(nullptr, argus::RuleSettings());
}

void LivePage::setSource(const argus::TransactionSet* data, const argus::RuleSettings& settings)
{
    stop();
    data_ = data;
    settings_ = settings;
    analyzer_.reset();
    next_ = 0;
    alerts_ = 0;
    clearAlerts();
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
            analyzer_->subscribe(this); // аналізатор належить сторінці, відписка не потрібна
            analyzer_->start(*data_);
        } catch (const argus::ArgusError& error) {
            analyzer_.reset();
            QMessageBox::critical(this, "Не вдалося почати", fromStd(error.what()));
            return;
        }
    }
    timer_->start();
    updateStartButton();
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
        startButton_->setEnabled(false);
        return;
    }
    try {
        analyzer_->feed(data_->transactions()[next_]);
        ++next_;
    } catch (const argus::ArgusError& error) {
        stop();
        QMessageBox::critical(this, "Помилка аналізу", fromStd(error.what()));
    }
}

void LivePage::onTransactionAnalyzed(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings)
{
    progress_->setValue(static_cast<int>(analyzer_->liveReport().analyzedCount()));
    if (!findings.empty()) {
        ++alerts_;
        addAlert(transaction, findings);
    }
    updateCounters();
}

void LivePage::addAlert(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings)
{
    emptyState_->hide();
    feedLayout_->insertWidget(1, new AlertCard(transaction, findings));
    ++alertCards_;
    if (alertCards_ > kMaxFeedItems) {
        delete feedLayout_->itemAt(feedLayout_->count() - 2)->widget(); // найстаріша картка
        --alertCards_;
    }
}

void LivePage::clearAlerts()
{
    while (alertCards_ > 0) {
        delete feedLayout_->itemAt(1)->widget();
        --alertCards_;
    }
    emptyState_->show();
}

void LivePage::updateSpeed()
{
    const int perSecond = speed_->value();
    timer_->setInterval(1'000 / perSecond);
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
    updateStartButton();
}

void LivePage::updateStartButton()
{
    const bool running = timer_->isActive();
    startButton_->setText(running ? "Пауза" : "Старт");
    startButton_->setIcon(theme_.icon(running ? "pause" : "play", theme_.colors().onPrimary));
}

void LivePage::applyTheme(const Theme& theme)
{
    theme_ = theme;
    updateStartButton();
    restartButton_->setIcon(theme.icon("restart"));
}
