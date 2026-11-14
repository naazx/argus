#pragma once

class Theme;

class Themeable {
public:
    virtual ~Themeable() = default;
    virtual void applyTheme(const Theme& theme) = 0;
};
