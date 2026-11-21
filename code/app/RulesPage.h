#pragma once

#include <QWidget>

#include "argus/rule_factory.h"

class QCheckBox;
class QDoubleSpinBox;
class RuleBuilder;
class QGroupBox;
class QSpinBox;

class RulesPage final : public QWidget {
    Q_OBJECT

public:
    explicit RulesPage(QWidget* parent = nullptr);

    void setSettings(const argus::RuleSettings& settings);
    argus::RuleSettings settings() const;

signals:
    void settingsApplied(const argus::RuleSettings& settings);
    void compareRequested();

private:
    QGroupBox* createThresholdGroup();
    QGroupBox* createFrequencyGroup();
    QGroupBox* createDeviationGroup();
    QGroupBox* createCycleGroup();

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
    QCheckBox* perType_ = nullptr;

    QGroupBox* cycle_ = nullptr;
    QSpinBox* maxLength_ = nullptr;
    QSpinBox* cycleWindowHours_ = nullptr;

    RuleBuilder* builder_ = nullptr;
};
