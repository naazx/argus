#include "MainWindow.h"

#include <climits>
#include <filesystem>
#include <utility>

#include <QAction>
#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <QToolBar>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "LivePage.h"
#include "PerformancePage.h"
#include "QualityPage.h"
#include "RulesPage.h"
#include "TransactionsPage.h"
#include "argus/dataset_loader.h"
#include "argus/dataset_writer.h"
#include "argus/default_generator.h"
#include "argus/evaluator.h"
#include "argus/report_writer.h"
#include "argus/rule_settings_file.h"
#include "argus/version.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Argus " + fromStd(argus::version()));
    resize(1100, 700);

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

    auto* generate = new QAction("Згенерувати дані…", this);
    generate->setShortcut(QKeySequence::New); // ⌘N
    connect(generate, &QAction::triggered, this, &MainWindow::generateData);

    auto* save = new QAction("Зберегти дані…", this);
    save->setShortcut(QKeySequence::Save); // ⌘S
    connect(save, &QAction::triggered, this, &MainWindow::saveData);

    auto* saveReport = new QAction("Зберегти звіт…", this);
    saveReport->setShortcut(QKeySequence("Ctrl+E")); // у Qt «Ctrl» на Mac означає ⌘, тож це ⌘E
    connect(saveReport, &QAction::triggered, this, &MainWindow::saveReport);

    auto* openRules = new QAction("Відкрити налаштування правил…", this);
    connect(openRules, &QAction::triggered, this, &MainWindow::openRuleSettings);
    auto* saveRules = new QAction("Зберегти налаштування правил…", this);
    connect(saveRules, &QAction::triggered, this, &MainWindow::saveRuleSettings);

    // На macOS Qt сам переносить це меню у верхній рядок екрана, як у всіх Mac-програм.
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction(openFolder);
    fileMenu->addAction(openSampleAction);
    fileMenu->addAction(generate);
    fileMenu->addSeparator();
    fileMenu->addAction(save);
    fileMenu->addAction(saveReport);
    fileMenu->addSeparator();
    fileMenu->addAction(openRules);
    fileMenu->addAction(saveRules);

    QToolBar* toolBar = addToolBar("Файл");
    toolBar->setMovable(false);
    toolBar->addAction(openFolder);
    toolBar->addAction(openSampleAction);
    toolBar->addAction(generate);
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

    // QTabWidget — вкладки; кожна вкладка — окремий віджет зі своєю відповідальністю.
    tabs_ = new QTabWidget(area);
    transactionsPage_ = new TransactionsPage(tabs_);
    tabs_->addTab(transactionsPage_, "Транзакції");
    livePage_ = new LivePage(tabs_);
    tabs_->addTab(livePage_, "Живий режим");
    rulesPage_ = new RulesPage(tabs_);
    tabs_->addTab(rulesPage_, "Правила");
    qualityPage_ = new QualityPage(tabs_);
    tabs_->addTab(qualityPage_, "Якість правил");
    // Власний сигнал сторінки правил → метод вікна, який заново аналізує дані.
    connect(rulesPage_, &RulesPage::settingsApplied, this, &MainWindow::applySettings);
    performancePage_ = new PerformancePage(tabs_);
    tabs_->addTab(performancePage_, "Швидкодія");
    layout->addWidget(tabs_);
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

void MainWindow::generateData()
{
    // Маленький діалог з полем для числа. ok == false, якщо користувач натиснув «Скасувати».
    bool ok = false;
    const int seed = QInputDialog::getInt(this, "Згенерувати дані",
        "Зерно генератора (те саме зерно — ті самі дані):", 42, 0, INT_MAX, 1, &ok);
    if (!ok)
        return;

    try {
        argus::GeneratedData generated = argus::makeDefaultGenerator(static_cast<unsigned>(seed)).generate();
        showDataset(std::make_unique<argus::TransactionSet>(std::move(generated.data)),
            std::make_unique<argus::Labels>(std::move(generated.labels)), QString("згенеровано, зерно %1").arg(seed));
    } catch (const std::exception& error) {
        QMessageBox::critical(this, "Не вдалося згенерувати дані", fromStd(error.what()));
    }
}

void MainWindow::saveData()
{
    if (!data_) {
        QMessageBox::information(this, "Немає даних", "Спершу відкрийте або згенеруйте дані.");
        return;
    }
    const QString directory = QFileDialog::getExistingDirectory(this, "Папка, куди зберегти CSV-файли");
    if (directory.isEmpty())
        return;

    try {
        argus::DatasetWriter().write(directory.toStdString(), *data_, labels_ ? *labels_ : argus::Labels());
        QMessageBox::information(this, "Збережено", "У папці " + directory + " записано accounts.csv, transactions.csv і labels.csv.");
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, "Не вдалося зберегти", fromStd(error.what()));
    }
}

void MainWindow::saveReport()
{
    if (!data_ || !report_) {
        QMessageBox::information(this, "Немає звіту", "Спершу відкрийте або згенеруйте дані.");
        return;
    }
    // Системне вікно «Зберегти як»; фільтр задає, які розширення пропонувати.
    QString selectedFilter;
    QString file = QFileDialog::getSaveFileName(
        this, "Зберегти звіт", "report.csv", "Таблиця CSV (*.csv);;JSON (*.json)", &selectedFilter);
    if (file.isEmpty())
        return;
    // Якщо розширення не вказали, беремо його з вибраного фільтра.
    if (!file.endsWith(".csv", Qt::CaseInsensitive) && !file.endsWith(".json", Qt::CaseInsensitive))
        file += selectedFilter.contains("json") ? ".json" : ".csv";

    try {
        // Фабричний метод вибирає нащадка ReportWriter за розширенням; далі — звичайний
        // поліморфний виклик write, і вікну байдуже, який це формат.
        const std::filesystem::path path = file.toStdString();
        argus::ReportWriter::forFile(path)->write(path, *report_, *data_);
        statusBar()->showMessage("Звіт збережено: " + file, 5'000);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, "Не вдалося зберегти звіт", fromStd(error.what()));
    }
}

void MainWindow::openRuleSettings()
{
    const QString file = QFileDialog::getOpenFileName(this, "Відкрити налаштування правил", "", "JSON (*.json)");
    if (file.isEmpty())
        return;
    try {
        const argus::RuleSettings settings = argus::RuleSettingsFile().load(file.toStdString());
        rulesPage_->setSettings(settings); // показати у формі
        applySettings(settings);           // і застосувати
    } catch (const argus::ArgusError& error) {
        // FileError, ParseError (не JSON — з рядком і стовпчиком) або ValidationError (не те значення).
        QMessageBox::critical(this, "Не вдалося відкрити налаштування", fromStd(error.what()));
    }
}

void MainWindow::saveRuleSettings()
{
    QString file = QFileDialog::getSaveFileName(this, "Зберегти налаштування правил", "rules.json", "JSON (*.json)");
    if (file.isEmpty())
        return;
    if (!file.endsWith(".json", Qt::CaseInsensitive))
        file += ".json";
    try {
        // Зберігаємо те, що зараз у формі, навіть якщо ще не натиснули «Застосувати».
        argus::RuleSettingsFile().save(file.toStdString(), rulesPage_->settings());
        statusBar()->showMessage("Налаштування збережено: " + file, 5'000);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, "Не вдалося зберегти налаштування", fromStd(error.what()));
    }
}

void MainWindow::loadFolder(const QString& directory)
{
    try {
        // toStdString дає UTF-8, і саме його std::filesystem чекає на macOS.
        const std::filesystem::path folder = directory.toStdString();
        const argus::DatasetLoader loader;
        argus::LoadResult loaded = loader.load(folder / "accounts.csv", folder / "transactions.csv");

        // labels.csv необов'язковий: є — оцінимо якість правил, немає — просто покажемо дані.
        std::unique_ptr<argus::Labels> labels;
        if (std::filesystem::exists(folder / "labels.csv"))
            labels = std::make_unique<argus::Labels>(loader.loadLabels(folder / "labels.csv", loaded.problems));

        showDataset(std::make_unique<argus::TransactionSet>(std::move(loaded.data)), std::move(labels),
            QDir(directory).dirName());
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

void MainWindow::showDataset(
    std::unique_ptr<argus::TransactionSet> data, std::unique_ptr<argus::Labels> labels, const QString& title)
{
    auto report = std::make_unique<argus::Report>(argus::RuleFactory().create(settings_).run(*data));

    // Спершу вкладки переходять на нові дані, і лише потім старі видаляються:
    // жодна вкладка ні на мить не дивиться на знищений об'єкт.
    showResults(data.get(), report.get(), labels.get());
    data_ = std::move(data);
    report_ = std::move(report);
    labels_ = std::move(labels);

    setWindowTitle("Argus — " + title);
    updateSummary();
}

void MainWindow::applySettings(const argus::RuleSettings& settings)
{
    try {
        // Фабрика перевіряє параметри (кидає ValidationError) ще до того, як ми щось змінили.
        argus::Analyzer analyzer = argus::RuleFactory().create(settings);
        settings_ = settings;
        if (data_) {
            auto report = std::make_unique<argus::Report>(analyzer.run(*data_));
            showResults(data_.get(), report.get(), labels_.get());
            report_ = std::move(report);
            updateSummary();
        }
        statusBar()->showMessage("Правила застосовано", 3'000); // рядок стану внизу вікна, зникне за 3 с
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, "Некоректні налаштування", fromStd(error.what()));
    }
}

void MainWindow::showResults(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels)
{
    transactionsPage_->setSource(data, report, labels);
    livePage_->setSource(data, settings_);
    if (labels != nullptr) {
        const argus::Evaluator evaluator;
        qualityPage_->showQuality(evaluator.evaluate(*report, *labels), evaluator.coverage(*report, *labels));
    } else {
        qualityPage_->showNoLabels();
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
        summary_->setText("Відкрийте папку з accounts.csv і transactions.csv (⌘O), приклад або згенеруйте дані (⌘N).");
        return;
    }

    QStringList counts;
    for (const auto& rule : report_->ruleNames())
        counts << QString("%1: %2").arg(fromStd(rule)).arg(report_->countFor(rule));

    QString text = QString("Транзакцій: %1 · підозрілих: %2 · спрацювання правил — %3")
                       .arg(report_->analyzedCount())
                       .arg(report_->suspiciousCount())
                       .arg(counts.join(", "));
    if (labels_)
        text += QString(" · насправді шахрайських: %1").arg(labels_->count());
    summary_->setText(text);
}
