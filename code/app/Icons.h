#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

class Icons {
public:
    static QIcon make(const QString& name, const QColor& color);
};
