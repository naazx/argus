#include "Icons.h"

#include <QHash>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace {

// Лише «нутрощі» SVG: контури й фігури. Обгортку з кольором і товщиною лінії додає make.
const QHash<QString, QString>& shapes()
{
    static const QHash<QString, QString> kShapes = {
        {"folder", R"(<path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/>)"},
        {"file", R"(<path d="M6 3h8l4 4v14H6z"/><path d="M14 3v4h4"/><path d="M9 13h6M9 17h4"/>)"},
        {"sparkles", R"(<path d="M11 3l1.9 5.1L18 10l-5.1 1.9L11 17l-1.9-5.1L4 10l5.1-1.9z"/><path d="M19 14l.8 2.2L22 17l-2.2.8L19 20l-.8-2.2L16 17l2.2-.8z"/>)"},
        {"save", R"(<path d="M5 3h11l3 3v15H5z"/><path d="M8 3v5h7V3"/><path d="M8 21v-7h8v7"/>)"},
        {"report", R"(<path d="M6 3h8l4 4v14H6z"/><path d="M14 3v4h4"/><path d="M12 10v7"/><path d="M9 14l3 3 3-3"/>)"},
        {"sun", R"(<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>)"},
        {"moon", R"(<path d="M20 14.5A8 8 0 0 1 9.5 4a8 8 0 1 0 10.5 10.5z"/>)"},
        {"monitor", R"(<rect x="3" y="4" width="18" height="12" rx="2"/><path d="M8 20h8M12 16v4"/>)"},
        {"table", R"(<rect x="3" y="4" width="18" height="16" rx="2"/><path d="M3 10h18M3 15h18M9 10v10"/>)"},
        {"activity", R"(<path d="M3 12h4l3-8 4 16 3-8h4"/>)"},
        {"sliders", R"(<path d="M4 6h9M17 6h3M4 12h3M11 12h9M4 18h11M19 18h1"/><circle cx="15" cy="6" r="2"/><circle cx="9" cy="12" r="2"/><circle cx="17" cy="18" r="2"/>)"},
        {"chart", R"(<path d="M3 20h18"/><rect x="5" y="11" width="3" height="9" rx="1"/><rect x="11" y="5" width="3" height="15" rx="1"/><rect x="17" y="14" width="3" height="6" rx="1"/>)"},
        {"zap", R"(<path d="M13 2L4 14h7l-1 8 9-12h-7z"/>)"},
        {"play", R"(<path d="M7 4l13 8-13 8z"/>)"},
        {"pause", R"(<path d="M8 5v14M16 5v14"/>)"},
        {"restart", R"(<path d="M3 12a9 9 0 1 0 3-6.7"/><path d="M3 4v5h5"/>)"},
        {"search", R"(<circle cx="11" cy="11" r="7"/><path d="M20 20l-3.5-3.5"/>)"},
        {"shield", R"(<path d="M12 3l8 3v6c0 5-3.5 8-8 9-4.5-1-8-4-8-9V6z"/><path d="M9 12l2 2 4-4"/>)"},
    };
    return kShapes;
}

QPixmap render(const QByteArray& svg, int size)
{
    // Малюємо у 2× більшу картинку: на Retina-екрані (devicePixelRatio = 2) іконка буде чіткою.
    constexpr qreal kScale = 2.0;
    QPixmap pixmap(static_cast<int>(size * kScale), static_cast<int>(size * kScale));
    pixmap.fill(Qt::transparent);
    QSvgRenderer renderer(svg);
    QPainter painter(&pixmap); // RAII: малювання завершиться в деструкторі painter
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter);
    pixmap.setDevicePixelRatio(kScale);
    return pixmap;
}

} // namespace

QIcon Icons::make(const QString& name, const QColor& color)
{
    const auto it = shapes().find(name);
    if (it == shapes().end())
        return {};

    const QString svg = QString(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" )"
                                R"(stroke="%1" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">%2</svg>)")
                            .arg(color.name(), it.value());
    const QByteArray bytes = svg.toUtf8();

    QIcon icon;
    for (const int size : {16, 20, 24})
        icon.addPixmap(render(bytes, size));
    return icon;
}
