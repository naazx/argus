#include "MainWindow.h"

#include <filesystem>
#include <utility>

#include <QAction>
#include <QDir>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStringList>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

#include "TransactionTableModel.h"
#include "argus/dataset_loader.h"
#include "argus/datetime.h"
#include "argus/default_rules.h"
#include "argus/money.h"
#include "argus/version.h"

namespace {

QString fromStd(const std::string& text)
{
    return QString::fromStdString(text);
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Argus " + fromStd(argus::version()));
    resize(1000, 650);

    createActions();
    setCentralWidget(createCentralArea());
    updateSummary();
}

void MainWindow::createActions()
{
    // QAction — одна команда, яку можна покласти і в меню, і на панель інструментів:
    // назва, клавіша і реакція задаються один раз.
    auto* openFolder = new QAction("Відкрити папку…", this);
    openFolder->setShortcut(QKeySequence::Open); // ⌘O на Mac, Ctrl+O на Windows
    // Сигнал triggered (дію вибрали) → слот chooseFolder цього вікна.
    connect(openFolder, &QAction::triggered, this, &MainWindow::chooseFolder);

    auto* openSampleAction = new QAction("Відкрити приклад", this);
    connect(openSampleAction, &QAction::triggered, this, &MainWindow::openSample);

    // На macOS Qt сам переносить це меню у верхній рядок екрана, як у всіх Mac-програм.
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction(openFolder);
    fileMenu->addAction(openSampleAction);

    QToolBar* toolBar = addToolBar("Файл");
    toolBar->setMovable(false);
    toolBar->addAction(openFolder);
    toolBar->addAction(openSampleAction);
}

QWidget* MainWindow::createCentralArea()
{
    // Розкладка (layout) сама розставляє віджети і змінює їхній розмір разом з вікном,
    // тому координат у пікселях ніде немає.
    auto* area = new QWidget(this);
    auto* layout = new QVBoxLayout(area);

    summary_ = new QLabel(area);
    summary_->setWordWrap(true);
    layout->addWidget(summary_);

    model_ = new TransactionTableModel(this);
    table_ = new QTableView(area);
    table_->setModel(model_);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setStretchLastSection(true);

    details_ = new QPlainTextEdit(area);
    details_->setReadOnly(true);
    details_->setPlaceholderText("Виберіть транзакцію, щоб побачити, чому вона підозріла.");

    // QSplitter — дві частини з роздільником, який користувач може тягнути мишкою.
    auto* splitter = new QSplitter(Qt::Vertical, area);
    splitter->addWidget(table_);
    splitter->addWidget(details_);
    splitter->setStretchFactor(0, 3); // таблиці втричі більше місця, ніж подробицям
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter);

    // Модель виділення існує лише після setModel. Її сигнал currentRowChanged приходить
    // щоразу, коли користувач вибирає інший рядок (мишкою або стрілками).
    connect(table_->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &MainWindow::showDetails);
    return area;
}

void MainWindow::chooseFolder()
{
    // Системне вікно вибору папки; порожній рядок — користувач натиснув «Скасувати».
    const QString directory = QFileDialog::getExistingDirectory(this, "Папка з accounts.csv і transactions.csv");
    if (!directory.isEmpty())
        loadFolder(directory);
}

void MainWindow::openSample()
{
    // ARGUS_SAMPLE_DIR — шлях до code/data, переданий з CMake під час збірки.
    loadFolder(ARGUS_SAMPLE_DIR);
}

void MainWindow::loadFolder(const QString& directory)
{
    try {
        // toStdString дає UTF-8, і саме його std::filesystem чекає на macOS.
        const std::filesystem::path folder = directory.toStdString();
        argus::LoadResult loaded = argus::DatasetLoader().load(folder / "accounts.csv", folder / "transactions.csv");

        auto data = std::make_unique<argus::TransactionSet>(std::move(loaded.data));
        argus::Analyzer analyzer = argus::makeDefaultAnalyzer();
        auto report = std::make_unique<argus::Report>(analyzer.run(*data));

        // Спершу модель переходить на нові дані, і лише потім старі видаляються:
        // таблиця жодної миті не дивиться на знищений об'єкт.
        model_->setSource(data.get(), report.get());
        data_ = std::move(data);
        report_ = std::move(report);

        table_->resizeColumnsToContents();
        details_->clear();
        setWindowTitle("Argus — " + QDir(directory).dirName());
        updateSummary();

        if (!loaded.problems.empty())
            showLoadProblems(loaded.problems);
    } catch (const argus::ArgusError& error) {
        // Файлу немає або не той заголовок: дані не відкриті, попередні лишаються на екрані.
        QMessageBox::critical(this, "Не вдалося відкрити дані", fromStd(error.what()));
    } catch (const std::exception& error) {
        // Непередбачена помилка (наприклад, забракло пам'яті) — теж не падаємо.
        QMessageBox::critical(this, "Неочікувана помилка", fromStd(error.what()));
    }
}

void MainWindow::showLoadProblems(const std::vector<argus::ParseError>& problems)
{
    QStringList lines;
    for (const auto& problem : problems)
        lines << fromStd(problem.what());

    // Діалог з кнопкою «Show Details…», під якою повний список з номерами рядків.
    QMessageBox box(QMessageBox::Warning, "Частину даних пропущено",
        QString("Записів з помилками: %1. Решту даних завантажено.").arg(problems.size()), QMessageBox::Ok, this);
    box.setDetailedText(lines.join("\n"));
    box.exec(); // показати і чекати, доки користувач закриє (модальний діалог)
}

void MainWindow::updateSummary()
{
    if (!data_ || !report_) {
        summary_->setText("Відкрийте папку з accounts.csv і transactions.csv (⌘O) або «Відкрити приклад».");
        return;
    }

    QStringList counts;
    for (const auto& rule : report_->ruleNames())
        counts << QString("%1: %2").arg(fromStd(rule)).arg(report_->countFor(rule));

    summary_->setText(QString("Транзакцій: %1 · підозрілих: %2 · спрацювання правил — %3")
            .arg(report_->analyzedCount())
            .arg(report_->suspiciousCount())
            .arg(counts.join(", ")));
}

void MainWindow::showDetails(const QModelIndex& current)
{
    const argus::Transaction* transaction = model_->transactionAt(current.row());
    if (transaction == nullptr || !report_) {
        details_->clear();
        return;
    }

    QStringList lines;
    lines << QString("%1 · %2 · %3 ₴")
                 .arg(fromStd(transaction->id()), fromStd(argus::formatTimestamp(transaction->timestamp())),
                     fromStd(argus::formatMoney(transaction->amount())));
    lines << QString("Від: %1   Кому: %2")
                 .arg(transaction->from().empty() ? "—" : fromStd(transaction->from()),
                     transaction->to().empty() ? "—" : fromStd(transaction->to()));
    lines << "";

    const auto findings = report_->findingsFor(transaction->id());
    if (findings.empty())
        lines << "Жодне правило не спрацювало.";
    for (const argus::Finding* finding : findings) {
        lines << QString("• %1 (підозра %2%): %3")
                     .arg(fromStd(finding->ruleName))
                     .arg(qRound(finding->score * 100))
                     .arg(fromStd(finding->reason));
    }
    details_->setPlainText(lines.join("\n"));
}
