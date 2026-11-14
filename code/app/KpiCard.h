#pragma once

#include <QFrame>

class QLabel;

class KpiCard final : public QFrame {
    Q_OBJECT

public:
    enum class Tone { Neutral, Primary, Danger, Accent };

    KpiCard(const QString& caption, QWidget* parent = nullptr);

    void setValue(const QString& value, const QString& hint, Tone tone = Tone::Neutral);

private:
    QLabel* caption_ = nullptr;
    QLabel* value_ = nullptr;
    QLabel* hint_ = nullptr;
};
