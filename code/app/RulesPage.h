#pragma once

#include <QWidget>

#include "argus/rule_factory.h"

class QDoubleSpinBox;
class QGroupBox;
class QSpinBox;

// Вкладка «Правила»: увімкнення і параметри кожного правила. Кнопка «Застосувати» випускає
// власний сигнал settingsApplied з новими налаштуваннями; хто їх застосує, сторінка не знає —
// з'єднання робить MainWindow (той самий Observer, що й у кнопок Qt).
class RulesPage final : public QWidget {
    Q_OBJECT

public:
    explicit RulesPage(QWidget* parent = nullptr);

    // Показати в полях ці налаштування.
    void setSettings(const argus::RuleSettings& settings);
    // Зібрати налаштування з полів.
    argus::RuleSettings settings() const;

signals:
    // Власний сигнал. Тіла в нього немає: його код генерує moc, а emit лише викликає всіх підписаних.
    void settingsApplied(const argus::RuleSettings& settings);

private:
    QGroupBox* createThresholdGroup();
    QGroupBox* createFrequencyGroup();
    QGroupBox* createDeviationGroup();
    QGroupBox* createCycleGroup();
    QGroupBox* createCombinedGroup();

    // Кожна група — рамка з галочкою в заголовку: галочка вмикає правило, а коли її зняти,
    // поля всередині стають неактивними.
    QGroupBox* threshold_ = nullptr;
    QDoubleSpinBox* personalLimit_ = nullptr;
    QDoubleSpinBox* businessLimit_ = nullptr;
    QDoubleSpinBox* merchantLimit_ = nullptr;

    QGroupBox* frequency_ = nullptr;
    QSpinBox* maxCount_ = nullptr;
    QSpinBox* frequencyWindow_ = nullptr;

    QGroupBox* deviation_ = nullptr;
    QDoubleSpinBox* maxZScore_ = nullptr;
    QSpinBox* minHistory_ = nullptr;

    QGroupBox* cycle_ = nullptr;
    QSpinBox* maxLength_ = nullptr;
    QSpinBox* cycleWindowHours_ = nullptr;

    QGroupBox* combined_ = nullptr;
    QDoubleSpinBox* combinedMinAmount_ = nullptr;
};
