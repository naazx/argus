#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

// Набір власних векторних іконок в одному стилі: контур 2 px, сітка 24×24, заокруглені кінці.
// Іконки зберігаються як SVG-текст, а колір підставляється під час малювання — тож та сама
// іконка буде темною на світлій темі і світлою на темній. Емодзі як іконки не використовуємо:
// вони виглядають по-різному на різних системах і не перефарбовуються.
class Icons {
public:
    // name — одна з назв у Icons.cpp (folder, file, sparkles, save, report, sun, moon, monitor,
    // table, activity, sliders, chart, zap, play, pause, restart, search, shield). Невідома назва — порожня іконка.
    static QIcon make(const QString& name, const QColor& color);
};
