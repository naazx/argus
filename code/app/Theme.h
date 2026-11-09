#pragma once

#include <QColor>
#include <QIcon>
#include <QPalette>
#include <QString>

// Кольори теми — «дизайн-токени»: кожен колір названо за роллю (фон, текст, тривога), а не за
// відтінком. Віджети ніде не пишуть «#DC2626», лише theme.colors().danger — тому зміна теми
// не вимагає правок у сторінках.
struct ThemeColors {
    QColor background;  // фон вікна
    QColor surface;     // картки, таблиці, поля
    QColor surfaceAlt;  // заголовки таблиць, неактивні елементи
    QColor border;      // рамки й роздільники
    QColor text;        // основний текст
    QColor textMuted;   // підписи, пояснення
    QColor primary;     // головні кнопки, вибране
    QColor primaryHover;
    QColor onPrimary;   // текст на primary
    QColor primarySoft; // фон вибраного рядка
    QColor accent;      // друга серія графіків, мітки «насправді»
    QColor danger;      // підозріле
    QColor dangerSoft;  // фон підозрілого рядка
    QColor success;
};

// Тема оформлення: кольори, таблиця стилів Qt (QSS) і іконки в кольорах теми.
// Значення (value object): дві теми створюються фабричними методами light() і dark(),
// копіюються вільно й нічого не змінюють навколо себе — застосовує тему MainWindow.
class Theme {
public:
    enum class Kind { Light, Dark };

    static Theme light();
    static Theme dark();

    Kind kind() const noexcept { return kind_; }
    bool isDark() const noexcept { return kind_ == Kind::Dark; }
    const ThemeColors& colors() const noexcept { return colors_; }

    // Таблиця стилів для всього застосунку (qApp->setStyleSheet).
    QString styleSheet() const;
    // Палітра для того, що QSS не охоплює (діалоги, підказки, стандартні кольори Qt).
    QPalette palette() const;

    // Векторна іконка з набору Icons у кольорі тексту теми (або заданому кольорі).
    QIcon icon(const QString& name) const;
    QIcon icon(const QString& name, const QColor& color) const;

private:
    Theme(Kind kind, ThemeColors colors);

    Kind kind_;
    ThemeColors colors_;
};
