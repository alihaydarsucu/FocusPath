#pragma once

// FocusPath design system
// -------------------------
// Single source of truth for colors, spacing, radii and reusable QSS snippets.
// The visual language follows GNOME / libadwaita conventions (header bar,
// sidebar rail, flat "card" surfaces, restrained 1px borders, 12px radii).
// Colors come from the FocusPath logo: its navy is the accent for actions and
// selection, its green means "on task" (starting a session, focused time).
// Every text color here passes WCAG AA (4.5:1) on the window and view colors.

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QScrollArea>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QWidget>

namespace Theme {

// ---------------------------------------------------------------------------
// Palette
// ---------------------------------------------------------------------------

// Accent – a UI-weight step of the logo navy (#143361).
inline QColor accent()        { return QColor(0x1f, 0x4e, 0x8c); }
inline QColor accentHover()   { return QColor(0x19, 0x41, 0x76); }
inline QColor accentPressed() { return QColor(0x14, 0x33, 0x61); }
inline QColor accentSoft()    { return QColor(0xe6, 0xed, 0xf6); }

// Focus – the logo green. Fills (rings, bars, dots) use focus(); buttons and
// text on white use focusStrong() so white labels keep 5.4:1 contrast.
inline QColor focus()         { return QColor(0x2a, 0x8f, 0x2d); }
inline QColor focusStrong()   { return QColor(0x23, 0x7a, 0x26); }
inline QColor focusHover()    { return QColor(0x1d, 0x66, 0x20); }
inline QColor focusPressed()  { return QColor(0x17, 0x52, 0x1a); }

// Adwaita neutrals (light).
inline QColor windowBg()      { return QColor(0xf6, 0xf5, 0xf4); }
inline QColor viewBg()        { return QColor(0xff, 0xff, 0xff); }
inline QColor sidebarBg()     { return QColor(0xed, 0xec, 0xeb); }
inline QColor cardBg()        { return QColor(0xff, 0xff, 0xff); }
inline QColor border()        { return QColor(0xda, 0xd9, 0xd7); }
inline QColor borderStrong()  { return QColor(0xc8, 0xc7, 0xc5); }

// Text.
inline QColor textPrimary()   { return QColor(0x2e, 0x34, 0x36); }
inline QColor textSecondary() { return QColor(0x5e, 0x5c, 0x64); }
inline QColor textMuted()     { return QColor(0x69, 0x68, 0x6f); } // 4.5:1 on the sidebar

// Semantic.
inline QColor success()       { return focus(); }
inline QColor warning()       { return QColor(0xe5, 0xa5, 0x0a); }
inline QColor destructive()   { return QColor(0xc0, 0x1c, 0x28); }

/// Changes a widget's QSS variant at runtime (property selectors are only
/// re-evaluated after an unpolish/polish).
inline void setVariant(QWidget *w, const char *variant)
{
    w->setProperty("variant", variant);
    w->style()->unpolish(w);
    w->style()->polish(w);
}

/// Wraps a page so it scrolls, instead of squeezing, in a short window.
inline QScrollArea *scrollable(QWidget *page)
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(page);
    return scroll;
}

// Hex helpers for QSS strings.
inline QString hex(const QColor &c) { return c.name(QColor::HexRgb); }
inline QString rgba(const QColor &c, double a) {
    return QString("rgba(%1,%2,%3,%4)")
        .arg(c.red()).arg(c.green()).arg(c.blue())
        .arg(a, 0, 'f', 3);
}

// ---------------------------------------------------------------------------
// Metrics
// ---------------------------------------------------------------------------
// Windows and macOS draw the title bar, so their own move, resize and tiling
// (Snap Layouts, macOS window tiling) work. Linux keeps the GNOME-style frame.
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
inline constexpr bool nativeFrame = true;
#else
inline constexpr bool nativeFrame = false;
#endif

namespace Metrics {
inline constexpr int radius       = 12; // cards / popovers
inline constexpr int radiusSmall  = 8;  // buttons / inputs / nav items
inline constexpr int radiusWindow = 12; // outer window corner
inline constexpr int spacing      = 12;
inline constexpr int sidebarWidth = 232;
inline constexpr int sidebarCompactWidth = 60;
inline constexpr int compactBelow = 900; // window width where the sidebar shrinks
inline constexpr int headerHeight = 48;
} // namespace Metrics

// ---------------------------------------------------------------------------
// Application-wide stylesheet
// ---------------------------------------------------------------------------
// Applied once on the QApplication. Widgets with their own stylesheet override
// these rules locally, so pages should avoid inline styling where possible.

/// Display serif for page titles (bundled, OFL).
inline QString displayFamily() { return QStringLiteral("Newsreader Display"); }

inline QString appStyleSheet()
{
    const QString A       = hex(accent());
    const QString AH      = hex(accentHover());
    const QString AP      = hex(accentPressed());
    const QString ASoft   = hex(accentSoft());
    const QString Win     = hex(windowBg());
    const QString View    = hex(viewBg());
    const QString Card    = hex(cardBg());
    const QString Bdr     = hex(border());
    const QString BdrS    = hex(borderStrong());
    const QString Txt     = hex(textPrimary());
    const QString Txt2    = hex(textSecondary());
    const QString TxtM    = hex(textMuted());

    QString qss;

    // Base ---------------------------------------------------------------
    qss += QString(
        "QWidget { color:%1; font-size:14px; }"
        "QMainWindow, QDialog { background:%2; }"
        "QToolTip { background:%3; color:%4; border:1px solid %5; padding:4px 8px; }"
    ).arg(Txt, Win, View, Txt, Bdr);

    // QLabel -------------------------------------------------------------
    qss += QString(
        "QLabel { background:transparent; }"
        // One sans scale (12 / 13 / 14 / 15 / 24) and two weights (400, 600).
        // Page titles use a display serif (regular weight, never italic);
        // everything else stays in the UI sans.
        "QLabel[role=\"heading\"]  { font-family:'%4'; font-size:32px; font-weight:400; color:%1; }"
        "QLabel[role=\"title\"]    { font-family:'%4'; font-size:28px; font-weight:400; color:%1; }"
        "QLabel[role=\"subtitle\"] { font-size:13px; color:%2; }"
        "QLabel[role=\"section\"]  { font-size:15px; font-weight:600; color:%1; }"
        "QLabel[role=\"caption\"]  { font-size:12px; font-weight:600; color:%2; }"
        "QLabel[role=\"dim\"]      { font-size:13px; color:%3; }"
        "QLabel[role=\"metric\"]   { font-size:24px; font-weight:600; color:%1; }"
    ).arg(Txt, Txt2, TxtM, displayFamily());

    // Cards --------------------------------------------------------------
    qss += QString(
        "QFrame[card=\"true\"] {"
        "  background:%1;"
        "  border:1px solid %2;"
        "  border-radius:12px;"
        "}"
        "QFrame[card=\"true\"][interactive=\"true\"]:hover {"
        "  border:1px solid %3;"
        "  background:%4;"
        "}"
    ).arg(Card, Bdr, A, View);

    // Window shell (frameless CSD) --------------------------------------
    qss += QString(
        "QMainWindow, QWidget#WindowFrame { background:transparent; }"
        "QFrame#Root {"
        "  background:%1;"
        "  border:1px solid %2;"
        "  border-radius:12px;"
        "}"
    ).arg(Win, BdrS);

    // Header bar ---------------------------------------------------------
    qss += QString(
        "QWidget#HeaderBar {"
        "  background:%1;"
        "  border-top-left-radius:11px; border-top-right-radius:11px;"
        "  border-bottom:1px solid %2;"
        "}"
        "QLabel#HeaderTitle { font-size:14px; font-weight:600; color:%3; }"
        "QLabel#HeaderSubtitle { font-size:12px; color:%4; }"
        "QPushButton[headercontrol=\"true\"] {"
        "  background:transparent; border:none; border-radius:6px;"
        "  color:%3; font-size:15px;"
        "}"
        "QPushButton[headercontrol=\"true\"]:hover { background:%5; }"
        "QPushButton[headercontrol=\"close\"]:hover { background:%6; }"
    ).arg(Win, Bdr, Txt, TxtM, rgba(QColor(0,0,0), 0.08), hex(destructive()));

    // Sidebar ------------------------------------------------------------
    qss += QString(
        "QWidget#Sidebar {"
        "  background:%1;"
        "  border-bottom-left-radius:11px;"
        "  border-right:1px solid %2;"
        "}"
        "QLabel#SidebarBrand { font-size:15px; font-weight:600; color:%3; }"
        "QPushButton[nav=\"true\"] {"
        "  text-align:left; padding:8px 12px; border:none; border-radius:8px;"
        "  background:transparent; color:%4; font-size:14px; font-weight:500;"
        "}"
        "QPushButton[nav=\"true\"]:hover { background:%5; }"
        "QPushButton[nav=\"true\"]:disabled { background:transparent; color:#a8a7ac; }"
        "QPushButton[nav=\"true\"]:checked {"
        "  background:%6; color:%7; font-weight:600;"
        "}"
        "QStackedWidget#ContentArea {"
        "  background:%8;"
        "  border-bottom-right-radius:11px;"
        "}"
    ).arg(hex(sidebarBg()), Bdr, Txt, Txt2, rgba(QColor(0,0,0), 0.06), ASoft, A, View);

    // Buttons ------------------------------------------------------------
    qss += QString(
        "QPushButton {"
        "  background:%1; border:1px solid %2; border-radius:8px;"
        "  padding:7px 16px; color:%3; font-weight:600;"
        "}"
        "QPushButton:hover  { background:%4; }"
        "QPushButton:pressed{ background:%5; }"
        "QPushButton:disabled { color:%6; background:%4; }"
        "QPushButton[variant=\"suggested\"] {"
        "  background:%7; border:1px solid %7; color:#ffffff;"
        "}"
        "QPushButton[variant=\"suggested\"]:hover  { background:%8; border-color:%8; }"
        "QPushButton[variant=\"suggested\"]:pressed{ background:%9; border-color:%9; }"
        "QPushButton[variant=\"destructive\"] {"
        "  background:%10; border:1px solid %10; color:#ffffff;"
        "}"
        "QPushButton[variant=\"destructive\"]:hover { background:#a51620; border-color:#a51620; }"
        "QPushButton[variant=\"flat\"] { background:transparent; border:none; color:%3; }"
        "QPushButton[variant=\"flat\"]:hover { background:%11; }"
    ).arg(View, Bdr, Txt, rgba(QColor(0,0,0), 0.04), rgba(QColor(0,0,0), 0.08),
          TxtM, A, AH, AP, hex(destructive()), rgba(QColor(0,0,0), 0.06));

    // "start" = begins a focus session. Green everywhere, so the one action
    // that starts tracking is recognisable on every page.
    qss += QString(
        "QPushButton[variant=\"start\"] {"
        "  background:%1; border:1px solid %1; color:#ffffff;"
        "}"
        "QPushButton[variant=\"start\"]:hover  { background:%2; border-color:%2; }"
        "QPushButton[variant=\"start\"]:pressed{ background:%3; border-color:%3; }"
        "QPushButton:focus { outline:none; }"
        "QPushButton[variant=\"pill\"] { border-radius:16px; padding:6px 16px; }"
        // Round prev/next arrows of the week navigator.
        "QPushButton[variant=\"step\"] { border-radius:14px; padding:0; background:transparent; }"
        "QPushButton[variant=\"step\"]:hover { background:%4; }"
        "QPushButton[variant=\"step\"]:disabled { background:transparent; border-color:transparent; }"
    ).arg(hex(focusStrong()), hex(focusHover()), hex(focusPressed()), rgba(QColor(0,0,0), 0.05));

    // "choice" = a large selectable option (onboarding language cards).
    qss += QString(
        "QPushButton[variant=\"choice\"] {"
        "  background:%1; border:1px solid %2; border-radius:12px;"
        "  font-size:16px; font-weight:600; color:%3; padding:12px 18px;"
        "}"
        "QPushButton[variant=\"choice\"]:hover { border-color:%4; }"
        "QPushButton[variant=\"choice\"]:checked {"
        "  background:%5; border:2px solid %4; color:%4;"
        "}"
    ).arg(hex(viewBg()), hex(border()), hex(textPrimary()), hex(accent()),
          rgba(accent(), 0.08));

    // Inputs -------------------------------------------------------------
    qss += QString(
        "QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {"
        "  background:%1; border:1px solid %2; border-radius:8px;"
        "  padding:7px 10px; color:%3; selection-background-color:%4;"
        "}"
        "QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus,"
        "QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {"
        "  border:1px solid %4;"
        "}"
        "QComboBox::drop-down { border:none; width:26px; }"
        "QComboBox::down-arrow { image:url(:/icons/symbolic/pan-down-symbolic.svg); width:12px; height:12px; }"
        "QComboBox QAbstractItemView {"
        "  background:%1; border:1px solid %2; border-radius:8px; padding:4px; outline:0;"
        "}"
        "QComboBox QAbstractItemView::item { padding:6px 10px; border-radius:6px; }"
        "QComboBox QAbstractItemView::item:selected { background:%3; color:%4; }"
    ).arg(View, BdrS, Txt, A);

    // Segmented control / view switcher ----------------------------------
    qss += QString(
        "QFrame[segment=\"true\"] {"
        "  background:%1; border:none; border-radius:9px;"
        "}"
        "QPushButton[segment=\"true\"] {"
        "  background:transparent; border:none; border-radius:7px;"
        "  padding:6px 18px; color:%2; font-weight:600; font-size:13px;"
        "}"
        "QPushButton[segment=\"true\"]:hover { background:%3; }"
        "QPushButton[segment=\"true\"]:checked {"
        "  background:%4; border:1px solid %5; color:%6; font-weight:600;"
        "}"
    ).arg(rgba(QColor(0,0,0), 0.06), Txt2, rgba(QColor(0,0,0), 0.05),
          View, Bdr, Txt);

    // Info banner --------------------------------------------------------
    qss += QString(
        "QFrame[banner=\"true\"] {"
        "  background:%1; border:1px solid %2; border-radius:8px;"
        "}"
    ).arg(ASoft, rgba(accent(), 0.35));

    // Item views (lists) -------------------------------------------------
    qss += QString(
        "QListWidget, QListView, QTreeView {"
        "  background:%1; border:1px solid %2; border-radius:8px; outline:0; padding:2px;"
        "}"
        "QListWidget::item, QListView::item { border-radius:6px; }"
        "QListWidget::item:hover, QListView::item:hover { background:%3; }"
        "QListWidget::item:selected, QListView::item:selected {"
        "  background:%4; color:%5;"
        "}"
    ).arg(View, Bdr, rgba(QColor(0,0,0), 0.04), ASoft, Txt);

    // Popup menus --------------------------------------------------------
    qss += QString(
        "QMenu { background:%1; border:1px solid %2; border-radius:8px; padding:4px; }"
        "QMenu::item { padding:6px 24px 6px 12px; border-radius:6px; color:%3; }"
        "QMenu::item:selected { background:%4; color:%5; }"
        "QMenu::separator { height:1px; background:%2; margin:4px 8px; }"
    ).arg(View, Bdr, Txt, ASoft, Txt);

    // Check boxes --------------------------------------------------------
    qss += QString(
        "QCheckBox { spacing:8px; color:%1; }"
        "QCheckBox::indicator { width:16px; height:16px; border:1px solid %2;"
        "  border-radius:4px; background:%3; }"
        "QCheckBox::indicator:hover { border-color:%4; }"
        "QCheckBox::indicator:checked { background:%4; border-color:%4;"
        "  image:url(:/pictures/check.svg); }"
    ).arg(Txt, BdrS, View, A);

    // Tabs ---------------------------------------------------------------
    qss += QString(
        "QTabWidget::pane { border:none; background:transparent; }"
        "QTabBar { qproperty-drawBase:0; }"
        "QTabBar::tab {"
        "  background:transparent; border:none; border-radius:8px;"
        "  padding:7px 14px; margin-right:4px; color:%1; font-weight:600;"
        "}"
        "QTabBar::tab:hover { background:%2; }"
        "QTabBar::tab:selected { background:%3; color:%4; }"
    ).arg(Txt2, rgba(QColor(0,0,0), 0.05), ASoft, A);

    // Scrollbars ---------------------------------------------------------
    qss += QString(
        "QScrollBar:vertical { background:transparent; width:10px; margin:2px; }"
        "QScrollBar::handle:vertical { background:%1; border-radius:4px; min-height:32px; }"
        "QScrollBar::handle:vertical:hover { background:%2; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }"
        "QScrollBar:horizontal { background:transparent; height:10px; margin:2px; }"
        "QScrollBar::handle:horizontal { background:%1; border-radius:4px; min-width:32px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width:0; }"
        "QScrollArea { border:none; background:transparent; }"
        "QScrollArea > QWidget > QWidget { background:transparent; }"
    ).arg(rgba(QColor(0,0,0), 0.18), rgba(QColor(0,0,0), 0.30));

    // Slider -------------------------------------------------------------
    qss += QString(
        "QSlider::groove:horizontal { height:4px; background:%1; border-radius:2px; }"
        "QSlider::sub-page:horizontal { background:%2; border-radius:2px; }"
        "QSlider::handle:horizontal {"
        "  background:%3; border:2px solid %2; width:16px; height:16px;"
        "  margin:-7px 0; border-radius:9px;"
        "}"
    ).arg(rgba(QColor(0,0,0), 0.10), A, View);

    // The system rounds and outlines its own window frame.
    if (nativeFrame)
        qss += "QFrame#Root { border:none; border-radius:0; }"
               "QWidget#HeaderBar, QWidget#Sidebar, QStackedWidget#ContentArea { border-radius:0; }";

    return qss;
}

// ---------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------
// FocusPath ships its own UI face, "Inter FP": Inter (OFL, see
// resources/fonts/OFL.txt) subset to Latin/Turkish with tabular figures baked
// in, so the countdown and every duration column keep a fixed width while the
// digits change. Bundling it also means the layout no longer depends on which
// sans the distribution happens to install. Cantarell stays as a fallback.

inline QString uiFamily() { return QStringLiteral("Inter FP"); }

inline void loadBundledFonts()
{
    for (const char *weight : {"Regular", "Medium", "SemiBold", "Bold"})
        QFontDatabase::addApplicationFont(QString(":/fonts/InterFP-%1.ttf").arg(weight));
    QFontDatabase::addApplicationFont(":/fonts/NewsreaderDisplay-Regular.ttf");
}

inline void applyFont(QApplication *app)
{
    loadBundledFonts();
    QFont base = app->font();
    const QStringList available = QFontDatabase::families();

    QStringList families;
    for (const QString &candidate : {uiFamily(), QStringLiteral("Cantarell"), QStringLiteral("Adwaita Sans")}) {
        if (available.contains(candidate) && !families.contains(candidate))
            families << candidate;
    }
    if (!families.contains(base.family()))
        families << base.family();
    for (const QString &emoji : {QStringLiteral("Noto Color Emoji"),
                                 QStringLiteral("Apple Color Emoji"),
                                 QStringLiteral("Segoe UI Emoji")}) {
        if (!families.contains(emoji))
            families << emoji;
    }

    base.setFamilies(families);
    base.setPointSizeF(10.5);
    app->setFont(base);
}

// ---------------------------------------------------------------------------
// Emoji
// ---------------------------------------------------------------------------
// A stylesheet "font-size" builds a new font and drops the application's
// fallback list, so color emoji (🧠, 🎯...) render as empty boxes. Labels that
// show a session icon must name the emoji font explicitly.

inline QString emojiFamilies()
{
    return QStringLiteral("'Noto Color Emoji', 'Apple Color Emoji', 'Segoe UI Emoji'");
}

/// Session badges share one quiet tile: the user's emoji carries the color.
/// (Names used to be hashed into a rainbow, so the same color meant nothing.)
inline QString badgeFrameCss(int radius)
{
    return QString("background:%1; border-radius:%2px; border:none;")
        .arg(hex(accentSoft())).arg(radius);
}

/// Style for the text inside a session badge: the emoji when there is one,
/// otherwise the initial in the accent color.
inline QString badgeTextCss(const QString &text, int px)
{
    const bool letter = !text.isEmpty() && text.at(0).isLetterOrNumber();
    if (letter)
        return QString("background:transparent; border:none; color:%1;"
                       " font-size:%2px; font-weight:600;").arg(hex(accent())).arg(px);
    return QString("background:transparent; border:none; font-family:%1; font-size:%2px;")
        .arg(emojiFamilies()).arg(px);
}

inline QFont emojiFont(int px)
{
    QFont f;
    f.setFamilies({QStringLiteral("Noto Color Emoji"), QStringLiteral("Apple Color Emoji"),
                   QStringLiteral("Segoe UI Emoji")});
    f.setPixelSize(px);
    return f;
}

// ---------------------------------------------------------------------------
// One-shot setup
// ---------------------------------------------------------------------------

inline void apply(QApplication *app)
{
    applyFont(app);
    app->setStyleSheet(appStyleSheet());
}

} // namespace Theme
