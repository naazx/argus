#include "RulesPage.h"

#include <cmath>

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "RuleBuilder.h"

namespace {

constexpr int kSecondsPerHour = 3'600;

QDoubleSpinBox* makeMoneyBox(QWidget* parent)
{
    auto* box = new QDoubleSpinBox(parent);
    box->setRange(1.0, 10'000'000.0);
    box->setDecimals(2);
    box->setSingleStep(500.0);
    box->setGroupSeparatorShown(true);
    box->setMinimumWidth(150);
    return box;
}

QSpinBox* makeIntBox(int min, int max, const QString& suffix, QWidget* parent)
{
    auto* box = new QSpinBox(parent);
    box->setRange(min, max);
    box->setSuffix(suffix);
    box->setMinimumWidth(150);
    return box;
}

QGroupBox* makeGroup(const QString& title, const QString& description, QFormLayout*& form, QWidget* parent)
{
    auto* group = new QGroupBox(title, parent);
    group->setCheckable(true);
    form = new QFormLayout(group);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(8);
    auto* text = new QLabel(description, group);
    text->setWordWrap(true);
    text->setProperty("role", "muted");
    form->addRow(text);
    return group;
}

argus::Cents toCents(const QDoubleSpinBox* box)
{
    return static_cast<argus::Cents>(std::llround(box->value() * 100.0));
}

double toHryvnias(argus::Cents cents)
{
    return static_cast<double>(cents) / 100.0;
}

} // namespace

RulesPage::RulesPage(QWidget* parent)
    : QWidget(parent)
{
    auto* grid = new QGridLayout();
    grid->addWidget(createThresholdGroup(), 0, 0);
    grid->addWidget(createFrequencyGroup(), 0, 1);
    grid->addWidget(createDeviationGroup(), 0, 2);
    grid->addWidget(createCycleGroup(), 1, 0);
    builder_ = new RuleBuilder(this);
    grid->addWidget(builder_, 1, 1, 1, 2);

    auto* apply = new QPushButton(tr("Apply"), this);
    apply->setDefault(true);
    apply->setProperty("variant", "primary");
    apply->setCursor(Qt::PointingHandCursor);
    auto* reset = new QPushButton(tr("Defaults"), this);
    auto* compare = new QPushButton(tr("Compare With…"), this);
    compare->setToolTip(tr("Run these rules and saved rule settings on the same data and compare the results"));
    connect(compare, &QPushButton::clicked, this, &RulesPage::compareRequested);

    connect(apply, &QPushButton::clicked, this, [this] { emit settingsApplied(settings()); });
    connect(reset, &QPushButton::clicked, this, [this] { setSettings(argus::RuleSettings()); });

    auto* buttons = new QHBoxLayout();
    buttons->addWidget(compare);
    buttons->addStretch();
    buttons->addWidget(reset);
    buttons->addWidget(apply);

    grid->setSpacing(12);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 8, 16, 16);
    layout->setSpacing(12);
    layout->addLayout(grid, 1);
    layout->addLayout(buttons);

    setSettings(argus::RuleSettings());
}

QGroupBox* RulesPage::createThresholdGroup()
{
    QFormLayout* form = nullptr;
    threshold_ = makeGroup(tr("Threshold"), tr("A single transaction is above the limit for the sender's account kind."), form, this);
    personalLimit_ = makeMoneyBox(threshold_);
    businessLimit_ = makeMoneyBox(threshold_);
    merchantLimit_ = makeMoneyBox(threshold_);
    form->addRow(tr("Person:"), personalLimit_);
    form->addRow(tr("Company:"), businessLimit_);
    form->addRow(tr("Merchant:"), merchantLimit_);
    return threshold_;
}

QGroupBox* RulesPage::createFrequencyGroup()
{
    QFormLayout* form = nullptr;
    frequency_ = makeGroup(tr("Frequency"), tr("Too many transactions from one account in a short time."), form, this);
    maxCount_ = makeIntBox(1, 100, "", frequency_);
    frequencyWindow_ = makeIntBox(1, 86'400, tr(" s"), frequency_);
    form->addRow(tr("At most transactions:"), maxCount_);
    form->addRow(tr("Within:"), frequencyWindow_);
    return frequency_;
}

QGroupBox* RulesPage::createDeviationGroup()
{
    QFormLayout* form = nullptr;
    deviation_ = makeGroup(tr("Deviation"), tr("The amount is far above usual for this account (z-score)."), form, this);
    maxZScore_ = new QDoubleSpinBox(deviation_);
    maxZScore_->setRange(0.5, 50.0);
    maxZScore_->setSingleStep(0.5);
    maxZScore_->setDecimals(1);
    minHistory_ = makeIntBox(2, 1'000, "", deviation_);
    form->addRow(tr("Allowed standard deviations:"), maxZScore_);
    form->addRow(tr("Minimum history:"), minHistory_);
    perType_ = new QCheckBox(tr("Separate statistics per transaction type"), deviation_);
    perType_->setToolTip(tr("Compare a transfer with past transfers and a purchase with past purchases"));
    form->addRow(perType_);
    return deviation_;
}

QGroupBox* RulesPage::createCycleGroup()
{
    QFormLayout* form = nullptr;
    cycle_ = makeGroup(tr("Cycle"), tr("Money went around a cycle A → B → … → A."), form, this);
    maxLength_ = makeIntBox(3, 10, "", cycle_);
    cycleWindowHours_ = makeIntBox(1, 72, tr(" h"), cycle_);
    form->addRow(tr("Max accounts in cycle:"), maxLength_);
    form->addRow(tr("Within:"), cycleWindowHours_);
    return cycle_;
}

void RulesPage::setSettings(const argus::RuleSettings& settings)
{
    threshold_->setChecked(settings.thresholdEnabled);
    personalLimit_->setValue(toHryvnias(settings.threshold.personal));
    businessLimit_->setValue(toHryvnias(settings.threshold.business));
    merchantLimit_->setValue(toHryvnias(settings.threshold.merchant));

    frequency_->setChecked(settings.frequencyEnabled);
    maxCount_->setValue(static_cast<int>(settings.frequency.maxCount));
    frequencyWindow_->setValue(static_cast<int>(settings.frequency.window));

    deviation_->setChecked(settings.deviationEnabled);
    maxZScore_->setValue(settings.deviation.maxZScore);
    minHistory_->setValue(static_cast<int>(settings.deviation.minHistory));
    perType_->setChecked(settings.deviation.perType);

    cycle_->setChecked(settings.cycleEnabled);
    maxLength_->setValue(static_cast<int>(settings.cycle.maxLength));
    cycleWindowHours_->setValue(static_cast<int>(settings.cycle.window / kSecondsPerHour));

    builder_->setRules(settings.composites);
}

argus::RuleSettings RulesPage::settings() const
{
    argus::RuleSettings result;
    result.thresholdEnabled = threshold_->isChecked();
    result.threshold = {toCents(personalLimit_), toCents(businessLimit_), toCents(merchantLimit_)};

    result.frequencyEnabled = frequency_->isChecked();
    result.frequency = {static_cast<std::size_t>(maxCount_->value()), frequencyWindow_->value()};

    result.deviationEnabled = deviation_->isChecked();
    result.deviation.maxZScore = maxZScore_->value();
    result.deviation.minHistory = static_cast<std::size_t>(minHistory_->value());
    result.deviation.perType = perType_->isChecked();

    result.cycleEnabled = cycle_->isChecked();
    result.cycle = {static_cast<std::size_t>(maxLength_->value()),
        static_cast<argus::Timestamp>(cycleWindowHours_->value()) * kSecondsPerHour};

    result.composites = builder_->rules();
    return result;
}
