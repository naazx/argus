#include "RulesPage.h"

#include <cmath>

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {

constexpr int kSecondsPerHour = 3'600;

// Поле для суми в гривнях. Ядро рахує в копійках, тому на межі множимо й ділимо на 100.
QDoubleSpinBox* makeMoneyBox(QWidget* parent)
{
    auto* box = new QDoubleSpinBox(parent);
    box->setRange(1.0, 10'000'000.0);
    box->setDecimals(2);
    box->setSingleStep(500.0);
    box->setSuffix(" ₴");
    box->setGroupSeparatorShown(true); // 10 000,00 замість 10000,00
    box->setMinimumWidth(150);
    return box;
}

QSpinBox* makeIntBox(int min, int max, const QString& suffix, QWidget* parent)
{
    auto* box = new QSpinBox(parent);
    box->setRange(min, max); // поле не дасть ввести значення поза межами
    box->setSuffix(suffix);
    box->setMinimumWidth(150); // однакова ширина з полями сум — рамки виглядають рівно
    return box;
}

QGroupBox* makeGroup(const QString& title, const QString& description, QFormLayout*& form, QWidget* parent)
{
    auto* group = new QGroupBox(title, parent);
    group->setCheckable(true);
    form = new QFormLayout(group); // підпис ліворуч, поле праворуч
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint); // поля компактні, не на всю ширину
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
    grid->addWidget(createCombinedGroup(), 1, 1);

    auto* apply = new QPushButton("Застосувати", this);
    apply->setDefault(true); // Enter натискає саме її
    apply->setProperty("variant", "primary");
    apply->setCursor(Qt::PointingHandCursor);
    auto* reset = new QPushButton("Стандартні значення", this);

    // emit — «випустити сигнал»: усі, хто підписався через connect, отримають налаштування.
    // Лямбда тут — слот без окремого методу.
    connect(apply, &QPushButton::clicked, this, [this] { emit settingsApplied(settings()); });
    connect(reset, &QPushButton::clicked, this, [this] { setSettings(argus::RuleSettings()); });

    auto* buttons = new QHBoxLayout();
    buttons->addStretch(); // порожнє місце зліва штовхає кнопки праворуч
    buttons->addWidget(reset);
    buttons->addWidget(apply);

    grid->setSpacing(12);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 8, 16, 16);
    layout->setSpacing(12);
    layout->addLayout(grid);
    layout->addLayout(buttons);
    layout->addStretch();

    setSettings(argus::RuleSettings());
}

QGroupBox* RulesPage::createThresholdGroup()
{
    QFormLayout* form = nullptr;
    threshold_ = makeGroup("Поріг", "Сума однієї операції більша за ліміт для типу рахунку відправника.", form, this);
    personalLimit_ = makeMoneyBox(threshold_);
    businessLimit_ = makeMoneyBox(threshold_);
    merchantLimit_ = makeMoneyBox(threshold_);
    form->addRow("Людина:", personalLimit_);
    form->addRow("Компанія:", businessLimit_);
    form->addRow("Продавець:", merchantLimit_);
    return threshold_;
}

QGroupBox* RulesPage::createFrequencyGroup()
{
    QFormLayout* form = nullptr;
    frequency_ = makeGroup("Частота", "Забагато операцій з одного рахунку за короткий час.", form, this);
    // Без суфікса «операцій»: «3 операцій» неграмотно, а відмінок під число поле не узгоджує.
    maxCount_ = makeIntBox(1, 100, "", frequency_);
    frequencyWindow_ = makeIntBox(1, 86'400, " с", frequency_);
    form->addRow("Операцій не більше:", maxCount_);
    form->addRow("За:", frequencyWindow_);
    return frequency_;
}

QGroupBox* RulesPage::createDeviationGroup()
{
    QFormLayout* form = nullptr;
    deviation_ = makeGroup("Відхилення", "Сума набагато більша за звичну для цього рахунку (z-оцінка).", form, this);
    maxZScore_ = new QDoubleSpinBox(deviation_);
    maxZScore_->setRange(0.5, 50.0);
    maxZScore_->setSingleStep(0.5);
    maxZScore_->setDecimals(1);
    minHistory_ = makeIntBox(2, 1'000, "", deviation_);
    form->addRow("Допустимо стандартних відхилень:", maxZScore_);
    form->addRow("Операцій в історії від:", minHistory_);
    return deviation_;
}

QGroupBox* RulesPage::createCycleGroup()
{
    QFormLayout* form = nullptr;
    cycle_ = makeGroup("Цикл", "Гроші пройшли по колу A → B → … → A.", form, this);
    maxLength_ = makeIntBox(3, 10, "", cycle_);
    cycleWindowHours_ = makeIntBox(1, 72, " год", cycle_);
    form->addRow("Рахунків у колі до:", maxLength_);
    form->addRow("За:", cycleWindowHours_);
    return cycle_;
}

QGroupBox* RulesPage::createCombinedGroup()
{
    QFormLayout* form = nullptr;
    combined_ = makeGroup("Незвична велика сума",
        "Складене правило: відхилення І сума не менша за поріг. Параметри відхилення — з сусідньої рамки.", form, this);
    combinedMinAmount_ = makeMoneyBox(combined_);
    form->addRow("Сума від:", combinedMinAmount_);
    return combined_;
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

    cycle_->setChecked(settings.cycleEnabled);
    maxLength_->setValue(static_cast<int>(settings.cycle.maxLength));
    cycleWindowHours_->setValue(static_cast<int>(settings.cycle.window / kSecondsPerHour));

    combined_->setChecked(settings.combinedEnabled);
    combinedMinAmount_->setValue(toHryvnias(settings.combinedMinAmount));
}

argus::RuleSettings RulesPage::settings() const
{
    argus::RuleSettings result;
    result.thresholdEnabled = threshold_->isChecked();
    result.threshold = {toCents(personalLimit_), toCents(businessLimit_), toCents(merchantLimit_)};

    result.frequencyEnabled = frequency_->isChecked();
    result.frequency = {static_cast<std::size_t>(maxCount_->value()), frequencyWindow_->value()};

    result.deviationEnabled = deviation_->isChecked();
    result.deviation = {maxZScore_->value(), static_cast<std::size_t>(minHistory_->value())};

    result.cycleEnabled = cycle_->isChecked();
    result.cycle = {static_cast<std::size_t>(maxLength_->value()),
        static_cast<argus::Timestamp>(cycleWindowHours_->value()) * kSecondsPerHour};

    result.combinedEnabled = combined_->isChecked();
    result.combinedMinAmount = toCents(combinedMinAmount_);
    return result;
}
