#include "Theme.h"

#include <utility>

#include "Icons.h"

namespace {

// Таблиця стилів Qt (QSS) — синтаксис як у CSS: «селектор { властивість: значення; }».
// Замість кольорів — назви токенів у @…@, їх підставляє Theme::styleSheet. Так одна таблиця
// стилів обслуговує обидві теми.
//
// Ритм відступів — кратний 4 px (4 / 8 / 12 / 16), радіуси — 8 px для елементів і 12 px для карток.
const char* kStyleTemplate = R"(
QWidget { color: @text@; font-size: 13px; }
QMainWindow, #centralArea, QTabWidget > QWidget, QStackedWidget > QWidget { background: @background@; }
QToolTip { background: @surface@; color: @text@; border: 1px solid @border@; padding: 6px 8px; border-radius: 6px; }
QLabel { background: transparent; }

/* Шапка */
#appTitle { font-size: 20px; font-weight: 600; }
#appSubtitle, QLabel[role="muted"] { color: @textMuted@; }
QLabel[role="heading"] { font-size: 15px; font-weight: 600; }

/* Картки */
#card, #kpiCard { background: @surface@; border: 1px solid @border@; border-radius: 12px; }
#kpiCaption { color: @textMuted@; font-size: 12px; font-weight: 600; }
#kpiValue { font-size: 26px; font-weight: 600; }
#kpiValue[tone="danger"] { color: @danger@; }
#kpiValue[tone="accent"] { color: @accent@; }
#kpiValue[tone="primary"] { color: @primary@; }
#kpiHint { color: @textMuted@; font-size: 12px; }

/* Панель інструментів */
QToolBar { background: @background@; border: none; border-bottom: 1px solid @border@; padding: 6px 12px; spacing: 4px; }
QToolBar QToolButton { background: transparent; border: 1px solid transparent; border-radius: 8px; padding: 6px 10px; }
QToolBar QToolButton:hover { background: @surfaceAlt@; }
QToolBar QToolButton:pressed { background: @primarySoft@; }

/* Перемикач теми: три кнопки в одній «таблетці» */
#themeSwitch { background: @surfaceAlt@; border: 1px solid @border@; border-radius: 10px; }
#themeSwitch QToolButton { border: none; border-radius: 7px; padding: 5px 10px; background: transparent; color: @textMuted@; }
#themeSwitch QToolButton:checked { background: @surface@; color: @text@; }
#themeSwitch QToolButton:hover:!checked { color: @text@; }

/* Вкладки: підкреслення під вибраною, без рамок */
QTabWidget::pane { border: none; border-top: 1px solid @border@; background: @background@; }
QTabWidget::tab-bar { left: 4px; }
QTabBar::tab { background: transparent; color: @textMuted@; padding: 9px 14px; margin-right: 2px; border: none; border-bottom: 2px solid transparent; font-weight: 500; }
QTabBar::tab:selected { color: @primary@; border-bottom: 2px solid @primary@; }
QTabBar::tab:hover:!selected { color: @text@; }

/* Таблиці */
QTableView { background: @surface@; border: 1px solid @border@; border-radius: 10px; gridline-color: @border@; outline: 0; selection-background-color: @primarySoft@; selection-color: @text@; }
/* Правил для QTableView::item навмисно немає: коли вони є, Qt малює клітинки сам і ігнорує
   колір фону з моделі (BackgroundRole) — зникла б підсвітка підозрілих рядків.
   Колір вибраного рядка задають selection-background-color і selection-color вище. */
QHeaderView { background: transparent; }
QHeaderView::section { background: @surfaceAlt@; color: @textMuted@; border: none; border-bottom: 1px solid @border@; padding: 6px 4px; font-size: 12px; font-weight: 600; }
QTableCornerButton::section { background: @surfaceAlt@; border: none; }

/* Списки й текстові панелі */
/* Стрічка тривог живого режиму: прокручувана картка, всередині — картки тривог */
#feed { background: @surface@; border: 1px solid @border@; border-radius: 10px; }
#feedContent { background: @surface@; }
#alertCard { background: @dangerSoft@; border: none; border-left: 3px solid @danger@; border-radius: 8px; }
#alertTitle { font-weight: 600; }
#alertRule { color: @danger@; font-weight: 600; }
#emptyState { color: @textMuted@; }
QPlainTextEdit, QTextEdit { background: @surface@; border: 1px solid @border@; border-radius: 10px; padding: 8px; selection-background-color: @primary@; selection-color: @onPrimary@; }

/* Галочки: квадрат з заокругленням; позначена — заливка кольором теми і біла галочка з ресурсів */
QCheckBox { spacing: 8px; }
QCheckBox::indicator, QGroupBox::indicator { width: 16px; height: 16px; border: 1px solid @border@; border-radius: 4px; background: @surface@; }
QCheckBox::indicator:hover, QGroupBox::indicator:hover { border-color: @primary@; }
QCheckBox::indicator:checked, QGroupBox::indicator:checked { background: @primary@; border-color: @primary@; image: url(:/icons/check.svg); }

/* Кнопки: звичайна — контурна, головна (variant="primary") — заливка */
QPushButton { background: @surface@; border: 1px solid @border@; border-radius: 8px; padding: 7px 16px; font-weight: 500; }
QPushButton:hover { background: @surfaceAlt@; }
QPushButton:pressed { background: @primarySoft@; }
QPushButton:focus { border: 1px solid @primary@; }
QPushButton:disabled { color: @textMuted@; background: @surfaceAlt@; }
QPushButton[variant="primary"] { background: @primary@; color: @onPrimary@; border: 1px solid @primary@; }
QPushButton[variant="primary"]:hover { background: @primaryHover@; border-color: @primaryHover@; }
QPushButton[variant="primary"]:disabled { background: @surfaceAlt@; color: @textMuted@; border-color: @border@; }

/* Поля вводу */
QSpinBox, QDoubleSpinBox, QLineEdit { background: @surface@; border: 1px solid @border@; border-radius: 7px; padding: 4px 6px; min-height: 22px; selection-background-color: @primary@; selection-color: @onPrimary@; }
QSpinBox:focus, QDoubleSpinBox:focus, QLineEdit:focus { border: 1px solid @primary@; }
QSpinBox:disabled, QDoubleSpinBox:disabled { color: @textMuted@; background: @surfaceAlt@; }
QAbstractSpinBox { padding-right: 22px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 20px; border: none; border-left: 1px solid @border@; background: transparent; }
QAbstractSpinBox::up-button { subcontrol-position: top right; border-top-right-radius: 7px; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; border-bottom-right-radius: 7px; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: @surfaceAlt@; }
QAbstractSpinBox::up-arrow { image: url(:/icons/chevron-up.svg); width: 10px; height: 10px; }
QAbstractSpinBox::down-arrow { image: url(:/icons/chevron-down.svg); width: 10px; height: 10px; }

/* Рамки правил — картки з галочкою в заголовку */
QGroupBox { background: @surface@; border: 1px solid @border@; border-radius: 12px; margin-top: 0; padding: 40px 16px 14px 16px; font-weight: 600; font-size: 14px; }
QGroupBox::title { subcontrol-origin: border; subcontrol-position: top left; left: 16px; top: 14px; padding: 0; background: transparent; }
QGroupBox QLabel { font-weight: 400; }

/* Повзунок і смуга прогресу */
QSlider::groove:horizontal { height: 4px; background: @surfaceAlt@; border-radius: 2px; }
QSlider::sub-page:horizontal { background: @primary@; border-radius: 2px; }
QSlider::handle:horizontal { background: @surface@; border: 2px solid @primary@; width: 14px; height: 14px; margin: -7px 0; border-radius: 9px; }
QProgressBar { background: @surfaceAlt@; border: none; border-radius: 4px; max-height: 8px; color: transparent; }
QProgressBar::chunk { background: @primary@; border-radius: 4px; }

/* Смуги прокрутки: тонкі, без стрілок */
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle { background: @border@; border-radius: 4px; min-height: 30px; min-width: 30px; }
QScrollBar::handle:hover { background: @textMuted@; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

QSplitter::handle { background: transparent; }
QStatusBar { background: @background@; color: @textMuted@; border-top: 1px solid @border@; }
QMenu { background: @surface@; border: 1px solid @border@; border-radius: 8px; padding: 4px; }
QMenu::item { padding: 6px 16px; border-radius: 6px; }
QMenu::item:selected { background: @primarySoft@; }
QChartView { background: transparent; border: none; }
)";

} // namespace

Theme::Theme(Kind kind, ThemeColors colors)
    : kind_(kind)
    , colors_(std::move(colors))
{
}

// Палітри підібрано за рекомендаціями дизайн-системи «щільний дашборд для фінансової аналітики»:
// стриманий синій для дій, бурштиновий акцент, червоний лише для підозрілого. Контраст основного
// тексту з фоном — понад 4.5:1 в обох темах (вимога WCAG AA).
Theme Theme::light()
{
    ThemeColors c;
    c.background = QColor("#F8FAFC");
    c.surface = QColor("#FFFFFF");
    c.surfaceAlt = QColor("#F1F5F9");
    c.border = QColor("#E2E8F0");
    c.text = QColor("#0F172A");
    c.textMuted = QColor("#475569");
    c.primary = QColor("#1D4ED8");
    c.primaryHover = QColor("#1E40AF");
    c.onPrimary = QColor("#FFFFFF");
    c.primarySoft = QColor("#DBEAFE");
    c.accent = QColor("#D97706");
    c.danger = QColor("#DC2626");
    c.dangerSoft = QColor("#FEE2E2");
    c.success = QColor("#16A34A");
    return Theme(Kind::Light, c);
}

// Темна тема — не інвертована світла: тонові відтінки slate, а яскраві кольори трохи світліші,
// щоб на темному фоні мали достатній контраст.
Theme Theme::dark()
{
    ThemeColors c;
    c.background = QColor("#0B1220");
    c.surface = QColor("#131C2E");
    c.surfaceAlt = QColor("#1A2438");
    c.border = QColor("#26324A");
    c.text = QColor("#F1F5F9");
    c.textMuted = QColor("#94A3B8");
    c.primary = QColor("#3B82F6");
    c.primaryHover = QColor("#60A5FA");
    c.onPrimary = QColor("#FFFFFF");
    c.primarySoft = QColor("#1E3A5F");
    c.accent = QColor("#F59E0B");
    c.danger = QColor("#F87171");
    c.dangerSoft = QColor("#3B1D27");
    c.success = QColor("#22C55E");
    return Theme(Kind::Dark, c);
}

QString Theme::styleSheet() const
{
    QString sheet = kStyleTemplate;
    const std::pair<const char*, QColor> tokens[] = {
        {"@background@", colors_.background},
        {"@surfaceAlt@", colors_.surfaceAlt},
        {"@surface@", colors_.surface},
        {"@border@", colors_.border},
        {"@textMuted@", colors_.textMuted},
        {"@text@", colors_.text},
        {"@primaryHover@", colors_.primaryHover},
        {"@primarySoft@", colors_.primarySoft},
        {"@primary@", colors_.primary},
        {"@onPrimary@", colors_.onPrimary},
        {"@accent@", colors_.accent},
        {"@dangerSoft@", colors_.dangerSoft},
        {"@danger@", colors_.danger},
    };
    for (const auto& [token, color] : tokens)
        sheet.replace(token, color.name());
    return sheet;
}

QPalette Theme::palette() const
{
    QPalette p;
    p.setColor(QPalette::Window, colors_.background);
    p.setColor(QPalette::WindowText, colors_.text);
    p.setColor(QPalette::Base, colors_.surface);
    p.setColor(QPalette::AlternateBase, colors_.surfaceAlt);
    p.setColor(QPalette::Text, colors_.text);
    p.setColor(QPalette::Button, colors_.surface);
    p.setColor(QPalette::ButtonText, colors_.text);
    p.setColor(QPalette::Highlight, colors_.primary);
    p.setColor(QPalette::HighlightedText, colors_.onPrimary);
    p.setColor(QPalette::ToolTipBase, colors_.surface);
    p.setColor(QPalette::ToolTipText, colors_.text);
    p.setColor(QPalette::PlaceholderText, colors_.textMuted);
    p.setColor(QPalette::Link, colors_.primary);
    p.setColor(QPalette::Mid, colors_.border);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, colors_.textMuted);
    return p;
}

QIcon Theme::icon(const QString& name) const
{
    return Icons::make(name, colors_.text);
}

QIcon Theme::icon(const QString& name, const QColor& color) const
{
    return Icons::make(name, color);
}
