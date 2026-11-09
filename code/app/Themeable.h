#pragma once

class Theme;

// Інтерфейс: віджет, який сам перефарбовує те, що не охоплює таблиця стилів, — графіки,
// кольори рядків таблиці, іконки. MainWindow при зміні теми проходить по всіх Themeable
// і викликає applyTheme, не знаючи, що саме кожна сторінка перефарбовує (поліморфізм).
class Themeable {
public:
    virtual ~Themeable() = default;
    virtual void applyTheme(const Theme& theme) = 0;
};
