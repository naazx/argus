#include "MainWindow.h"

#include <climits>
#include <filesystem>
#include <utility>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QMimeData>
#include <QFileDialog>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QTranslator>
#include <QStatusBar>
#include <QStringList>
#include <QStyleHints>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#include "CompareDialog.h"
#include "DisplayText.h"
#include "GraphPage.h"
#include "KpiCard.h"
#include "Language.h"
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
    setAcceptDrops(true);

    if (language::load(*translator_))
        QCoreApplication::installTranslator(translator_.get());
    buildUi();

    const QString saved = QSettings().value(kThemeKey, "system").toString();
    setThemeChoice(saved == "light" ? ThemeChoice::Light : saved == "dark" ? ThemeChoice::Dark : ThemeChoice::System);

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (themeChoice_ == ThemeChoice::System)
            applyCurrentTheme();
    });
}

MainWindow::~MainWindow()
{
    QCoreApplication::removeTranslator(translator_.get());
}

void MainWindow::buildUi()
{
    languageActions_.clear();
    createActions();
    setCentralWidget(createCentralArea());
    rulesPage_->setSettings(settings_);
    if (data_)
        showResults(data_.get(), report_.get(), labels_.get());
    updateSummary();
}

void MainWindow::retranslate()
{
    QCoreApplication::removeTranslator(translator_.get());
    translator_ = std::make_unique<QTranslator>();
    if (language::load(*translator_))
        QCoreApplication::installTranslator(translator_.get());

    const int tab = tabs_->currentIndex();
    removeToolBar(toolBar_);
    delete toolBar_;
    delete actionsOwner_;
    setMenuBar(new QMenuBar(this));
    takeCentralWidget()->deleteLater();

    buildUi();
    tabs_->setCurrentIndex(tab);
    setThemeChoice(themeChoice_);
    if (source_.kind != Source::Kind::None)
        setWindowTitle("Argus — " + sourceTitle());
}

void MainWindow::createActions()
{
    actionsOwner_ = new QObject(this); // owns every action, so a language switch can drop them at once

    auto* openFolder = openFolderAction_ = new QAction(tr("Open Folder…"), actionsOwner_);
    openFolder->setShortcut(QKeySequence::Open);
    connect(openFolder, &QAction::triggered, this, &MainWindow::chooseFolder);

    auto* openSampleAction = openSampleAction_ = new QAction(tr("Sample"), actionsOwner_);
    connect(openSampleAction, &QAction::triggered, this, &MainWindow::openSample);

    auto* generate = generateAction_ = new QAction(tr("Generate…"), actionsOwner_);
    generate->setShortcut(QKeySequence::New);
    connect(generate, &QAction::triggered, this, &MainWindow::generateData);

    auto* save = new QAction(tr("Save Data…"), actionsOwner_);
    save->setShortcut(QKeySequence::Save);
    connect(save, &QAction::triggered, this, &MainWindow::saveData);

    auto* saveReport = saveReportAction_ = new QAction(tr("Report…"), actionsOwner_);
    saveReport->setShortcut(QKeySequence("Ctrl+E"));
    connect(saveReport, &QAction::triggered, this, &MainWindow::saveReport);

    auto* openRules = new QAction(tr("Open Rule Settings…"), actionsOwner_);
    connect(openRules, &QAction::triggered, this, &MainWindow::openRuleSettings);
    auto* saveRules = new QAction(tr("Save Rule Settings…"), actionsOwner_);
    connect(saveRules, &QAction::triggered, this, &MainWindow::saveRuleSettings);

    QMenu* fileMenu = menuBar()->addMenu(tr("File"));
    fileMenu->addAction(openFolder);
    fileMenu->addAction(openSampleAction);
    fileMenu->addAction(generate);
    fileMenu->addSeparator();
    fileMenu->addAction(save);
    fileMenu->addAction(saveReport);
    fileMenu->addSeparator();
    fileMenu->addAction(openRules);
    fileMenu->addAction(saveRules);

    auto* themeGroup = new QActionGroup(actionsOwner_);
    lightAction_ = new QAction(tr("Light"), themeGroup);
    darkAction_ = new QAction(tr("Dark"), themeGroup);
    systemAction_ = new QAction(tr("System"), themeGroup);
    for (QAction* action : {lightAction_, darkAction_, systemAction_}) {
        action->setCheckable(true);
        action->setToolTip(tr("Theme: %1").arg(action->text().toLower()));
    }
    connect(lightAction_, &QAction::triggered, this, [this] { setThemeChoice(ThemeChoice::Light); });
    connect(darkAction_, &QAction::triggered, this, [this] { setThemeChoice(ThemeChoice::Dark); });
    connect(systemAction_, &QAction::triggered, this, [this] { setThemeChoice(ThemeChoice::System); });
    QMenu* viewMenu = menuBar()->addMenu(tr("View"));
    viewMenu->addActions(themeGroup->actions());

    auto* languageGroup = new QActionGroup(actionsOwner_);
    QMenu* languageMenu = viewMenu->addMenu(tr("Language"));
    struct Choice {
        const char* code;
        const char* name;
        const char* shortName;
    };
    const Choice languages[] = {{language::kEnglish, "English", "EN"}, {language::kUkrainian, "Українська", "UA"}};
    for (const auto& [code, name, shortName] : languages) {
        QAction* action = languageMenu->addAction(name);
        action->setCheckable(true);
        action->setChecked(language::saved() == code);
        action->setData(QString(shortName));
        languageGroup->addAction(action);
        languageActions_.push_back(action);
        connect(action, &QAction::triggered, this, [this, code = QString(code)] { setLanguage(code); });
    }

    QToolBar* toolBar = toolBar_ = addToolBar(tr("File"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolBar->setIconSize(QSize(18, 18));
    toolBar->addAction(openFolder);
    toolBar->addAction(openSampleAction);
    toolBar->addAction(generate);
    toolBar->addSeparator();
    toolBar->addAction(saveReport);
    openFolder->setToolTip(tr("Open a folder with accounts.csv and transactions.csv (⌘O)"));
    openSampleAction->setToolTip(tr("Open the built-in sample data"));
    generate->setToolTip(tr("Generate data with fraud scenarios (⌘N)"));
    saveReport->setToolTip(tr("Save the report as CSV or JSON (⌘E)"));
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

    auto* languageSwitch = new QFrame(header);
    languageSwitch->setObjectName("themeSwitch"); // same pill look as the theme switch
    auto* languageLayout = new QHBoxLayout(languageSwitch);
    languageLayout->setContentsMargins(3, 3, 3, 3);
    languageLayout->setSpacing(2);
    for (QAction* action : languageActions_) {
        auto* button = new QToolButton(languageSwitch);
        button->setDefaultAction(action);
        button->setText(action->data().toString());
        button->setToolTip(action->text());
        button->setCursor(Qt::PointingHandCursor);
        languageLayout->addWidget(button);
    }

    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(logo_);
    layout->addLayout(titles);
    layout->addStretch();
    layout->addWidget(languageSwitch, 0, Qt::AlignVCenter);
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

    totalCard_ = new KpiCard(tr("Transactions"), area);
    suspiciousCard_ = new KpiCard(tr("Suspicious"), area);
    hitsCard_ = new KpiCard(tr("Rule hits"), area);
    qualityCard_ = new KpiCard(tr("Quality (F1)"), area);
    auto* cards = new QHBoxLayout();
    cards->setSpacing(12);
    for (KpiCard* card : {totalCard_, suspiciousCard_, hitsCard_, qualityCard_})
        cards->addWidget(card, 1);
    layout->addLayout(cards);

    tabs_ = new QTabWidget(area);
    tabs_->setIconSize(QSize(16, 16));
    transactionsPage_ = new TransactionsPage(tabs_);
    tabs_->addTab(transactionsPage_, tr("Transactions"));
    graphPage_ = new GraphPage(tabs_);
    tabs_->addTab(graphPage_, tr("Transfers"));
    connect(graphPage_, &GraphPage::accountClicked, this, [this](const QString& id) {
        transactionsPage_->showAccount(id);
        tabs_->setCurrentWidget(transactionsPage_);
    });
    livePage_ = new LivePage(tabs_);
    tabs_->addTab(livePage_, tr("Live"));
    rulesPage_ = new RulesPage(tabs_);
    tabs_->addTab(rulesPage_, tr("Rules"));
    qualityPage_ = new QualityPage(tabs_);
    tabs_->addTab(qualityPage_, tr("Rule Quality"));
    connect(rulesPage_, &RulesPage::settingsApplied, this, &MainWindow::applySettings);
    connect(rulesPage_, &RulesPage::compareRequested, this, &MainWindow::compareRuleSets);
    performancePage_ = new PerformancePage(tabs_);
    tabs_->addTab(performancePage_, tr("Performance"));
    layout->addWidget(tabs_, 1);

    themeables_ = {transactionsPage_, graphPage_, livePage_, qualityPage_, performancePage_};
    return area;
}

void MainWindow::chooseFolder()
{
    const QString directory = QFileDialog::getExistingDirectory(this, tr("Folder with accounts.csv and transactions.csv"));
    if (!directory.isEmpty())
        loadFolder(directory);
}

void MainWindow::openSample()
{
    // the sample lives in resources, the loader reads files: copy it to a temporary folder
    QTemporaryDir folder;
    for (const char* name : {"accounts.csv", "transactions.csv"}) {
        if (!folder.isValid() || !QFile::copy(QString(":/sample/") + name, folder.filePath(name))) {
            QMessageBox::critical(this, tr("Could not open the data"), tr("The built-in sample is not available."));
            return;
        }
    }
    loadFolder(folder.path(), {Source::Kind::Sample, 0, {}});
}

void MainWindow::setLanguage(const QString& code)
{
    if (code == language::saved())
        return;
    language::save(code);
    // the triggering action is rebuilt too, so switch after its signal returns
    QTimer::singleShot(0, this, &MainWindow::retranslate);
}

void MainWindow::generateData()
{
    bool ok = false;
    const int seed = QInputDialog::getInt(this, tr("Generate Data"),
        tr("Generator seed (same seed, same data):"), 42, 0, INT_MAX, 1, &ok);
    if (ok)
        generate(seed);
}

void MainWindow::generate(int seed)
{
    try {
        argus::GeneratedData generated = argus::makeDefaultGenerator(static_cast<unsigned>(seed)).generate();
        showDataset(std::make_unique<argus::TransactionSet>(std::move(generated.data)),
            std::make_unique<argus::Labels>(std::move(generated.labels)), Source{Source::Kind::Generated, seed, {}});
    } catch (const std::exception& error) {
        QMessageBox::critical(this, tr("Could not generate data"), fromStd(error.what()));
    }
}

void MainWindow::saveData()
{
    if (!data_) {
        QMessageBox::information(this, tr("No data"), tr("Open or generate data first."));
        return;
    }
    const QString directory = QFileDialog::getExistingDirectory(this, tr("Folder to save the CSV files to"));
    if (directory.isEmpty())
        return;

    try {
        argus::DatasetWriter().write(directory.toStdString(), *data_, labels_ ? *labels_ : argus::Labels());
        QMessageBox::information(this, tr("Saved"), tr("Wrote accounts.csv, transactions.csv and labels.csv to %1.").arg(directory));
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, tr("Could not save"), fromStd(error.what()));
    }
}

void MainWindow::saveReport()
{
    if (!data_ || !report_) {
        QMessageBox::information(this, tr("No report"), tr("Open or generate data first."));
        return;
    }
    QString selectedFilter;
    QString file = QFileDialog::getSaveFileName(
        this, tr("Save Report"), "report.csv", tr("CSV table (*.csv);;JSON (*.json)"), &selectedFilter);
    if (file.isEmpty())
        return;
    if (!file.endsWith(".csv", Qt::CaseInsensitive) && !file.endsWith(".json", Qt::CaseInsensitive))
        file += selectedFilter.contains("json") ? ".json" : ".csv";

    try {
        const std::filesystem::path path = file.toStdString();
        argus::ReportWriter::forFile(path)->write(path, *report_, *data_);
        statusBar()->showMessage(tr("Report saved: ") + file, 5'000);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, tr("Could not save the report"), fromStd(error.what()));
    }
}

void MainWindow::openRuleSettings()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Open Rule Settings"), "", "JSON (*.json)");
    if (!file.isEmpty())
        loadRuleSettings(file);
}

void MainWindow::loadRuleSettings(const QString& file)
{
    try {
        const argus::RuleSettings settings = argus::RuleSettingsFile().load(file.toStdString());
        rulesPage_->setSettings(settings);
        applySettings(settings);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, tr("Could not open the settings"), fromStd(error.what()));
    }
}

void MainWindow::compareRuleSets()
{
    if (!data_) {
        QMessageBox::information(this, tr("No data"), tr("Open or generate data first."));
        return;
    }
    const QString file = QFileDialog::getOpenFileName(this, tr("Compare With Rule Settings"), "", "JSON (*.json)");
    if (file.isEmpty())
        return;
    try {
        const argus::RuleSettings other = argus::RuleSettingsFile().load(file.toStdString());
        const argus::RuleSetComparison comparison
            = argus::compareRuleSets(*data_, labels_.get(), rulesPage_->settings(), other);
        CompareDialog(comparison, labels_.get(), QFileInfo(file).fileName(), this).exec();
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, tr("Could not compare"), fromStd(error.what()));
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls() && !event->mimeData()->urls().first().toLocalFile().isEmpty())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event)
{
    const QFileInfo dropped(event->mimeData()->urls().first().toLocalFile());
    event->acceptProposedAction();
    if (dropped.isDir())
        loadFolder(dropped.filePath());
    else if (dropped.suffix().compare("json", Qt::CaseInsensitive) == 0)
        loadRuleSettings(dropped.filePath());
    else if (dropped.suffix().compare("csv", Qt::CaseInsensitive) == 0)
        loadFolder(dropped.absolutePath()); // a CSV file stands for the folder it lies in
    else
        statusBar()->showMessage(tr("Drop a folder with CSV files or a rule settings JSON file"), 5'000);
}

void MainWindow::saveRuleSettings()
{
    QString file = QFileDialog::getSaveFileName(this, tr("Save Rule Settings"), "rules.json", "JSON (*.json)");
    if (file.isEmpty())
        return;
    if (!file.endsWith(".json", Qt::CaseInsensitive))
        file += ".json";
    try {
        argus::RuleSettingsFile().save(file.toStdString(), rulesPage_->settings());
        statusBar()->showMessage(tr("Settings saved: ") + file, 5'000);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, tr("Could not save the settings"), fromStd(error.what()));
    }
}

QString MainWindow::sourceTitle() const
{
    switch (source_.kind) {
    case Source::Kind::Sample: return tr("sample");
    case Source::Kind::Generated: return tr("generated, seed %1").arg(source_.seed);
    case Source::Kind::Folder: return source_.folder;
    case Source::Kind::None: break;
    }
    return {};
}

void MainWindow::loadFolder(const QString& directory, Source source)
{
    if (source.kind == Source::Kind::Folder && source.folder.isEmpty())
        source.folder = directory;
    try {
        const std::filesystem::path folder = directory.toStdString();
        const argus::DatasetLoader loader;
        argus::LoadResult loaded = loader.load(folder / "accounts.csv", folder / "transactions.csv");

        std::unique_ptr<argus::Labels> labels;
        if (std::filesystem::exists(folder / "labels.csv"))
            labels = std::make_unique<argus::Labels>(loader.loadLabels(folder / "labels.csv", loaded.problems));

        showDataset(std::make_unique<argus::TransactionSet>(std::move(loaded.data)), std::move(labels),
            std::move(source));
        if (!loaded.problems.empty())
            showLoadProblems(loaded.problems);
    } catch (const argus::ArgusError& error) {
        // the previous data stays on screen
        QMessageBox::critical(this, tr("Could not open the data"), fromStd(error.what()));
    } catch (const std::exception& error) {
        QMessageBox::critical(this, tr("Unexpected error"), fromStd(error.what()));
    }
}

void MainWindow::showDataset(
    std::unique_ptr<argus::TransactionSet> data, std::unique_ptr<argus::Labels> labels, Source source)
{
    auto report = std::make_unique<argus::Report>(argus::RuleFactory().create(settings_).run(*data));

    // point the tabs at the new data first, then delete the old
    showResults(data.get(), report.get(), labels.get());
    data_ = std::move(data);
    report_ = std::move(report);
    labels_ = std::move(labels);

    if (source.kind == Source::Kind::Folder)
        source.folder = QDir(source.folder).dirName();
    source_ = std::move(source);
    setWindowTitle("Argus — " + sourceTitle());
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
        statusBar()->showMessage(tr("Rules applied"), 3'000);
    } catch (const argus::ArgusError& error) {
        QMessageBox::critical(this, tr("Invalid settings"), fromStd(error.what()));
    }
}

void MainWindow::showResults(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels)
{
    transactionsPage_->setSource(data, report, labels);
    graphPage_->setSource(data, report);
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

    QMessageBox box(QMessageBox::Warning, tr("Some data was skipped"),
        tr("Records with errors: %1. The rest of the data is loaded.").arg(problems.size()), QMessageBox::Ok, this);
    box.setDetailedText(lines.join("\n"));
    box.exec();
}

void MainWindow::updateSummary()
{
    if (!data_ || !report_) {
        subtitle_->setText(tr("Transaction analysis and fraud detection"));
        const QString hint = tr("open, generate or drop data here");
        for (KpiCard* card : {totalCard_, suspiciousCard_, hitsCard_, qualityCard_})
            card->setValue("—", hint);
        return;
    }
    subtitle_->setText(sourceTitle());

    const std::size_t total = report_->analyzedCount();
    const std::size_t suspicious = report_->suspiciousCount();
    totalCard_->setValue(QLocale().toString(static_cast<qulonglong>(total)),
        tr("accounts: %1").arg(data_->accounts().size()));

    const double share = total == 0 ? 0.0 : 100.0 * static_cast<double>(suspicious) / static_cast<double>(total);
    suspiciousCard_->setValue(QLocale().toString(static_cast<qulonglong>(suspicious)),
        tr("%1 % of all transactions").arg(share, 0, 'f', 1), KpiCard::Tone::Danger);

    std::size_t hits = 0;
    std::size_t topCount = 0;
    QString topRule = "—";
    for (const auto& rule : report_->ruleNames()) {
        const std::size_t count = report_->countFor(rule);
        hits += count;
        if (count > topCount) {
            topCount = count;
            topRule = ruleTitle(rule);
        }
    }
    hitsCard_->setValue(QLocale().toString(static_cast<qulonglong>(hits)),
        topCount == 0 ? tr("no rule fired") : tr("most often: %1 (%2)").arg(topRule).arg(topCount));

    if (labels_) {
        const argus::RuleQuality all = argus::Evaluator().evaluate(*report_, *labels_).back();
        qualityCard_->setValue(QString::number(all.f1(), 'f', 2),
            tr("precision %1 % · recall %2 %").arg(qRound(all.precision() * 100)).arg(qRound(all.recall() * 100)),
            KpiCard::Tone::Primary);
    } else {
        qualityCard_->setValue("—", tr("no ground truth (labels.csv)"));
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
    const char* tabIcons[] = {"table", "graph", "activity", "sliders", "chart", "zap"};
    for (int i = 0; i < tabs_->count(); ++i)
        tabs_->setTabIcon(i, theme.icon(tabIcons[i], theme.colors().textMuted));
    logo_->setPixmap(theme.icon("eye", theme.colors().primary).pixmap(QSize(32, 32)));

    for (Themeable* page : themeables_)
        page->applyTheme(theme);
}
