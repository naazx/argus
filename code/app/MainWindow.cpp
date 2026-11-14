#include "MainWindow.h"

#include <climits>
#include <filesystem>
#include <utility>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QStringList>
#include <QStyleHints>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "KpiCard.h"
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

namespace {

const char* kThemeKey = "appearance/theme";

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Argus " + fromStd(argus::version()));
    resize(1280, 820);
    setMinimumSize(1000, 640);

    createActions();
    setCentralWidget(createCentralArea());
    updateSummary();

    const QString saved = QSettings().value(kThemeKey, "system").toString();
    setThemeChoice(saved == "light" ? ThemeChoice::Light : saved == "dark" ? ThemeChoice::Dark : ThemeChoice::System);

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (themeChoice_ == ThemeChoice::System)
            applyCurrentTheme();
    });
}

void MainWindow::createActions()
{
    auto* openFolder = openFolderAction_ = new QAction("Відкрити папку…", this);
    openFolder->setShortcut(QKeySequence::Open);
    connect(openFolder, &QAction::triggered, this, &MainWindow::chooseFolder);

    auto* openSampleAction = openSampleAction_ = new QAction("Приклад", this);
    connect(openSampleAction, &QAction::triggered, this, &MainWindow::openSample);

    auto* generate = generateAction_ = new QAction("Згенерувати…", this);
    generate->setShortcut(QKeySequence::New);
    connect(generate, &QAction::triggered, this, &MainWindow::generateData);

    auto* save = new QAction("Зберегти дані…", this);
    save->setShortcut(QKeySequence::Save);
    connect(save, &QAction::triggered, this, &MainWindow::saveData);

    auto* saveReport = saveReportAction_ = new QAction("Звіт…", this);
    saveReport->setShortcut(QKeySequence("Ctrl+E"));
    connect(saveReport, &QAction::triggered, this, &MainWindow::saveReport);

    auto* openRules = new QAction("Відкрити налаштування правил…", this);
    connect(openRules, &QAction::triggered, this, &MainWindow::openRuleSettings);
    auto* saveRules = new QAction("Зберегти налаштування правил…", this);
    connect(saveRules, &QAction::triggered, this, &MainWindow::saveRuleSettings);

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

    auto* themeGroup = new QActionGroup(this);
    lightAction_ = new QAction("Світла", themeGroup);
    darkAction_ = new QAction("Темна", themeGroup);
    systemAction_ = new QAction("Як у системі", themeGroup);
    for (QAction* action : {lightAction_, darkAction_, systemAction_}) {
        action->setCheckable(true);
        action->setToolTip("Тема: " + action->text().toLower());
    }
    connect(lightAction_, &QAction::triggered, this, [this] { setThemeChoice(ThemeChoice::Light); });
    connect(darkAction_, &QAction::triggered, this, [this] { setThemeChoice(ThemeChoice::Dark); });
    connect(systemAction_, &QAction::triggered, this, [this] { setThemeChoice(ThemeChoice::System); });
    QMenu* viewMenu = menuBar()->addMenu("Вигляд");
    viewMenu->addActions(themeGroup->actions());

    QToolBar* toolBar = addToolBar("Файл");
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolBar->setIconSize(QSize(18, 18));
    toolBar->addAction(openFolder);
    toolBar->addAction(openSampleAction);
    toolBar->addAction(generate);
    toolBar->addSeparator();
    toolBar->addAction(saveReport);
    openFolder->setToolTip("Відкрити папку з accounts.csv і transactions.csv (⌘O)");
    openSampleAction->setToolTip("Відкрити вбудований приклад даних");
    generate->setToolTip("Згенерувати дані зі сценаріями шахрайства (⌘N)");
    saveReport->setToolTip("Зберегти звіт у CSV або JSON (⌘E)");
}

QWidget* MainWindow::createHeader()
{
    auto* header = new QWidget(this);

    logo_ = new QLabel(header);
    auto* title = new QLabel("Argus", header);
    title->setObjectName("appTitle");
    subtitle_ = new QLabel(header);
    subtitle_->setObjectName("appSubtitle");

    auto* titles = new QVBoxLayout();
    titles->setSpacing(0);
    titles->addWidget(title);
    titles->addWidget(subtitle_);

    auto* themeSwitch = new QFrame(header);
    themeSwitch->setObjectName("themeSwitch");
    auto* switchLayout = new QHBoxLayout(themeSwitch);
    switchLayout->setContentsMargins(3, 3, 3, 3);
    switchLayout->setSpacing(2);
    for (QAction* action : {lightAction_, darkAction_, systemAction_}) {
        auto* button = new QToolButton(themeSwitch);
        button->setDefaultAction(action);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setIconSize(QSize(16, 16));
        button->setCursor(Qt::PointingHandCursor);
        switchLayout->addWidget(button);
    }

    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(logo_);
    layout->addLayout(titles);
    layout->addStretch();
    layout->addWidget(themeSwitch, 0, Qt::AlignVCenter);
    return header;
}

QWidget* MainWindow::createCentralArea()
{
    auto* area = new QWidget(this);
    area->setObjectName("centralArea");
    auto* layout = new QVBoxLayout(area);
    layout->setContentsMargins(20, 16, 20, 12);
    layout->setSpacing(16);
    layout->addWidget(createHeader());

    totalCard_ = new KpiCard("Транзакції", area);
    suspiciousCard_ = new KpiCard("Підозрілі", area);
    hitsCard_ = new KpiCard("Спрацювання правил", area);
    qualityCard_ = new KpiCard("Якість (F1)", area);
    auto* cards = new QHBoxLayout();
    cards->setSpacing(12);
    for (KpiCard* card : {totalCard_, suspiciousCard_, hitsCard_, qualityCard_})
        cards->addWidget(card, 1);
    layout->addLayout(cards);

    tabs_ = new QTabWidget(area);
    tabs_->setIconSize(QSize(16, 16));
    transactionsPage_ = new TransactionsPage(tabs_);
    tabs_->addTab(transactionsPage_, "Транзакції");
    livePage_ = new LivePage(tabs_);
    tabs_->addTab(livePage_, "Живий режим");
    rulesPage_ = new RulesPage(tabs_);
    tabs_->addTab(rulesPage_, "Правила");
    qualityPage_ = new QualityPage(tabs_);
    tabs_->addTab(qualityPage_, "Якість правил");
    connect(rulesPage_, &RulesPage::settingsApplied, this, &MainWindow::applySettings);
    performancePage_ = new PerformancePage(tabs_);
    tabs_->addTab(performancePage_, "Швидкодія");
    layout->addWidget(tabs_, 1);

    themeables_ = {transactionsPage_, livePage_, qualityPage_, performancePage_};
    return area;
}

void MainWindow::chooseFolder()
{
    const QString directory = QFileDialog::getExistingDirectory(this, "Папка з accounts.csv і transactions.csv");
    if (!directory.isEmpty())
        loadFolder(directory);
}

void MainWindow::openSample()
{
    loadFolder(ARGUS_SAMPLE_DIR);
}

void MainWindow::generateData()
{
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
    QString selectedFilter;
    QString file = QFileDialog::getSaveFileName(
        this, "Зберегти звіт", "report.csv", "Таблиця CSV (*.csv);;JSON (*.json)", &selectedFilter);
    if (file.isEmpty())
        return;
    if (!file.endsWith(".csv", Qt::CaseInsensitive) && !file.endsWith(".json", Qt::CaseInsensitive))
        file += selectedFilter.contains("json") ? ".json" : ".csv";

    try {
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
        rulesPage_->setSettings(settings);
        applySettings(settings);
    } catch (const argus::ArgusError& error) {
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
        argus::RuleSettingsFile().save(file.toStdString(), rulesPage_->settings());
        statusBar()->showMessage("Налаштування збережено: " + file, 5'000);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, "Не вдалося зберегти налаштування", fromStd(error.what()));
    }
}

void MainWindow::loadFolder(const QString& directory)
{
    try {
        const std::filesystem::path folder = directory.toStdString();
        const argus::DatasetLoader loader;
        argus::LoadResult loaded = loader.load(folder / "accounts.csv", folder / "transactions.csv");

        std::unique_ptr<argus::Labels> labels;
        if (std::filesystem::exists(folder / "labels.csv"))
            labels = std::make_unique<argus::Labels>(loader.loadLabels(folder / "labels.csv", loaded.problems));

        showDataset(std::make_unique<argus::TransactionSet>(std::move(loaded.data)), std::move(labels),
            QDir(directory).dirName());
        if (!loaded.problems.empty())
            showLoadProblems(loaded.problems);
    } catch (const argus::ArgusError& error) {
        // попередні дані лишаються на екрані
        QMessageBox::critical(this, "Не вдалося відкрити дані", fromStd(error.what()));
    } catch (const std::exception& error) {
        QMessageBox::critical(this, "Неочікувана помилка", fromStd(error.what()));
    }
}

void MainWindow::showDataset(
    std::unique_ptr<argus::TransactionSet> data, std::unique_ptr<argus::Labels> labels, const QString& title)
{
    auto report = std::make_unique<argus::Report>(argus::RuleFactory().create(settings_).run(*data));

    // спершу вкладки на нові дані, потім видаляємо старі
    showResults(data.get(), report.get(), labels.get());
    data_ = std::move(data);
    report_ = std::move(report);
    labels_ = std::move(labels);

    sourceTitle_ = title;
    setWindowTitle("Argus — " + title);
    updateSummary();
}

void MainWindow::applySettings(const argus::RuleSettings& settings)
{
    try {
        argus::Analyzer analyzer = argus::RuleFactory().create(settings);
        settings_ = settings;
        if (data_) {
            auto report = std::make_unique<argus::Report>(analyzer.run(*data_));
            showResults(data_.get(), report.get(), labels_.get());
            report_ = std::move(report);
            updateSummary();
        }
        statusBar()->showMessage("Правила застосовано", 3'000);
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

    QMessageBox box(QMessageBox::Warning, "Частину даних пропущено",
        QString("Записів з помилками: %1. Решту даних завантажено.").arg(problems.size()), QMessageBox::Ok, this);
    box.setDetailedText(lines.join("\n"));
    box.exec();
}

void MainWindow::updateSummary()
{
    if (!data_ || !report_) {
        subtitle_->setText("Аналіз транзакцій і виявлення шахрайства");
        const QString hint = "відкрийте дані";
        for (KpiCard* card : {totalCard_, suspiciousCard_, hitsCard_, qualityCard_})
            card->setValue("—", hint);
        return;
    }
    subtitle_->setText(sourceTitle_);

    const std::size_t total = report_->analyzedCount();
    const std::size_t suspicious = report_->suspiciousCount();
    totalCard_->setValue(QLocale().toString(static_cast<qulonglong>(total)),
        QString("рахунків: %1").arg(data_->accounts().size()));

    const double share = total == 0 ? 0.0 : 100.0 * static_cast<double>(suspicious) / static_cast<double>(total);
    suspiciousCard_->setValue(QLocale().toString(static_cast<qulonglong>(suspicious)),
        QString("%1 % від усіх транзакцій").arg(share, 0, 'f', 1), KpiCard::Tone::Danger);

    std::size_t hits = 0;
    std::size_t topCount = 0;
    QString topRule = "—";
    for (const auto& rule : report_->ruleNames()) {
        const std::size_t count = report_->countFor(rule);
        hits += count;
        if (count > topCount) {
            topCount = count;
            topRule = fromStd(rule);
        }
    }
    hitsCard_->setValue(QLocale().toString(static_cast<qulonglong>(hits)),
        topCount == 0 ? QString("жодне правило не спрацювало") : QString("найчастіше: %1 (%2)").arg(topRule).arg(topCount));

    if (labels_) {
        const argus::RuleQuality all = argus::Evaluator().evaluate(*report_, *labels_).back();
        qualityCard_->setValue(QString::number(all.f1(), 'f', 2),
            QString("точність %1 % · повнота %2 %").arg(qRound(all.precision() * 100)).arg(qRound(all.recall() * 100)),
            KpiCard::Tone::Primary);
    } else {
        qualityCard_->setValue("—", "немає правильних відповідей (labels.csv)");
    }
}

void MainWindow::setThemeChoice(ThemeChoice choice)
{
    themeChoice_ = choice;
    const char* name = choice == ThemeChoice::Light ? "light" : choice == ThemeChoice::Dark ? "dark" : "system";
    QSettings().setValue(kThemeKey, name);
    (choice == ThemeChoice::Light ? lightAction_ : choice == ThemeChoice::Dark ? darkAction_ : systemAction_)
        ->setChecked(true);
    applyCurrentTheme();
}

Theme MainWindow::resolveTheme() const
{
    switch (themeChoice_) {
    case ThemeChoice::Light: return Theme::light();
    case ThemeChoice::Dark: return Theme::dark();
    case ThemeChoice::System: break;
    }
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? Theme::dark() : Theme::light();
}

void MainWindow::applyCurrentTheme()
{
    const Theme theme = resolveTheme();

    qApp->setPalette(theme.palette());
    qApp->setStyleSheet(theme.styleSheet());

    openFolderAction_->setIcon(theme.icon("folder"));
    openSampleAction_->setIcon(theme.icon("file"));
    generateAction_->setIcon(theme.icon("sparkles"));
    saveReportAction_->setIcon(theme.icon("report"));
    lightAction_->setIcon(theme.icon("sun"));
    darkAction_->setIcon(theme.icon("moon"));
    systemAction_->setIcon(theme.icon("monitor"));
    const char* tabIcons[] = {"table", "activity", "sliders", "chart", "zap"};
    for (int i = 0; i < tabs_->count(); ++i)
        tabs_->setTabIcon(i, theme.icon(tabIcons[i], theme.colors().textMuted));
    logo_->setPixmap(theme.icon("shield", theme.colors().primary).pixmap(QSize(32, 32)));

    for (Themeable* page : themeables_)
        page->applyTheme(theme);
}
