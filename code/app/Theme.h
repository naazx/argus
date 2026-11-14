#pragma once

#include <QColor>
#include <QIcon>
#include <QPalette>
#include <QString>

struct ThemeColors {
    QColor background;
    QColor surface;
    QColor surfaceAlt;
    QColor border;
    QColor text;
    QColor textMuted;
    QColor primary;
    QColor primaryHover;
    QColor onPrimary;
    QColor primarySoft;
    QColor accent;
    QColor danger;
    QColor dangerSoft;
    QColor success;
};

class Theme {
public:
    enum class Kind { Light, Dark };

    static Theme light();
    static Theme dark();

    Kind kind() const noexcept { return kind_; }
    bool isDark() const noexcept { return kind_ == Kind::Dark; }
    const ThemeColors& colors() const noexcept { return colors_; }

    QString styleSheet() const;
    QPalette palette() const;

    QIcon icon(const QString& name) const;
    QIcon icon(const QString& name, const QColor& color) const;

private:
    Theme(Kind kind, ThemeColors colors);

    Kind kind_;
    ThemeColors colors_;
};
