#include "KpiCard.h"

#include <QFont>
#include <QLabel>
#include <QStyle>
#include <QVBoxLayout>

namespace {

const char* toneName(KpiCard::Tone tone)
{
    switch (tone) {
    case KpiCard::Tone::Neutral: return "neutral";
    case KpiCard::Tone::Primary: return "primary";
    case KpiCard::Tone::Danger: return "danger";
    case KpiCard::Tone::Accent: return "accent";
    }
    return "neutral";
}

} // namespace

KpiCard::KpiCard(const QString& caption, QWidget* parent)
    : QFrame(parent)
{
    // objectName — «ідентифікатор» для таблиці стилів: селектор #kpiCard знайде саме ці рамки.
    setObjectName("kpiCard");

    caption_ = new QLabel(caption.toUpper(), this);
    caption_->setObjectName("kpiCaption");
    value_ = new QLabel("—", this);
    value_->setObjectName("kpiValue");
    // Цифри однакової ширини (tabular figures): число не «стрибає», коли змінюється.
    QFont font = value_->font();
    font.setFeature(QFont::Tag("tnum"), 1);
    value_->setFont(font);
    hint_ = new QLabel(this);
    hint_->setObjectName("kpiHint");
    hint_->setWordWrap(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(2);
    layout->addWidget(caption_);
    layout->addWidget(value_);
    layout->addWidget(hint_);
    layout->addStretch();
}

void KpiCard::setValue(const QString& value, const QString& hint, Tone tone)
{
    value_->setText(value);
    hint_->setText(hint);
    value_->setProperty("tone", toneName(tone));
    // Після зміни властивості Qt сам стиль не перераховує: просимо віджет «переодягнутися».
    value_->style()->unpolish(value_);
    value_->style()->polish(value_);
}
