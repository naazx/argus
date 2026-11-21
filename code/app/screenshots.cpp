#include <QAction>
#include <QApplication>
#include <QDir>
#include <QEventLoop>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QTabWidget>
#include <QTableView>
#include <QTimer>

#include "Language.h"
#include "CompareDialog.h"
#include "MainWindow.h"
#include "TransactionsPage.h"
#include "argus/default_generator.h"
#include "argus/rule_set_comparison.h"

namespace {

void wait(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

QPushButton* button(QWidget* root, const char* context, const char* text)
{
    const QString label = QCoreApplication::translate(context, text);
    for (QPushButton* candidate : root->findChildren<QPushButton*>())
        if (candidate->text() == label)
            return candidate;
    return nullptr;
}

void prepareTab(MainWindow& window, const QString& tab)
{
    if (tab == "transactions") {
        auto* page = window.findChild<TransactionsPage*>();
        if (auto* search = page->findChild<QLineEdit*>())
            search->setText("X00"); // the account takeover thief: several rules fire at once
        wait(100);
        if (auto* table = page->findChild<QTableView*>())
            table->selectRow(0);
    } else if (tab == "live") {
        if (auto* slider = window.findChild<QSlider*>())
            slider->setValue(slider->maximum());
        if (QPushButton* start = button(&window, "LivePage", "Start"))
            start->click();
        wait(6000);
        if (QPushButton* pause = button(&window, "LivePage", "Pause"))
            pause->click();
    } else if (tab == "performance") {
        if (QPushButton* run = button(&window, "PerformancePage", "Run Benchmark"))
            run->click();
        // the benchmark runs in the background; wait while its button reads Cancel
        for (int i = 0; i < 240 && button(&window, "PerformancePage", "Cancel") != nullptr; ++i)
            wait(250);
    }
    wait(300);
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Argus Screenshots"); // own settings, the user's stay untouched
    QApplication::setOrganizationName("Argus");
    QApplication::setStyle("Fusion");

    if (argc < 2) {
        qWarning("usage: argus_screenshots <folder> [en|uk]");
        return 1;
    }
    const QDir folder(argv[1]);
    const QString language = argc > 2 ? argv[2] : "en";
    QDir().mkpath(folder.path());

    language::save(language::kEnglish); // start in English and switch live: this also tests the switch

    const QStringList tabs{"transactions", "transfers", "live", "rules", "quality", "performance"};
    for (const QString theme : {"light", "dark"}) {
        QSettings().setValue("appearance/theme", theme);
        MainWindow window;
        window.resize(1280, 900);
        window.show();
        window.generate(42);
        if (language != language::kEnglish) {
            for (QAction* action : window.findChildren<QAction*>())
                if (action->text() == "Українська")
                    action->trigger();
            wait(200);
        }
        auto* tabWidget = window.findChild<QTabWidget*>();
        for (int i = 0; i < tabs.size(); ++i) {
            tabWidget->setCurrentIndex(i);
            prepareTab(window, tabs[i]);
            window.grab().save(folder.filePath(QString("%1-%2-%3.png").arg(language, theme, tabs[i])));
        }

        // the same data with the plain deviation rule turned off
        const argus::GeneratedData generated = argus::makeDefaultGenerator(42).generate();
        argus::RuleSettings precise;
        precise.deviationEnabled = false;
        CompareDialog dialog(argus::compareRuleSets(generated.data, &generated.labels, argus::RuleSettings(), precise),
            &generated.labels, "rules-precise.json", &window);
        dialog.show();
        wait(300);
        dialog.grab().save(folder.filePath(QString("%1-%2-compare.png").arg(language, theme)));
    }
    return 0;
}
