#pragma once

// Thin wrapper around QIcon::fromTheme that
//   * makes sure the Adwaita icon theme is reachable even outside a full
//     GNOME session, and
//   * can tint monochrome "symbolic" icons so they follow our accent / text
//     colors (Qt's QIcon::fromTheme renders them in their baked-in color).

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QSize>
#include <QString>

struct AppEntry;

namespace IconProvider {

/// Configure theme name + search paths. Call once at startup.
void configure();

/// Plain themed icon (may render in its built-in color).
QIcon themeIcon(const QString &name);

/// A tinted copy of a symbolic icon. Falls back to [themeIcon] when the
/// underlying SVG cannot be found.
QPixmap tintedPixmap(const QString &name, const QColor &color, int size);

/// Icon that switches tint between the unchecked and checked state, so it can
/// be dropped straight into a checkable button.
QIcon toggleIcon(const QString &name, const QColor &off, const QColor &on, int size);

/// Convenience: single-color icon.
QIcon tintedIcon(const QString &name, const QColor &color, int size);

/// Full-color icon of a catalog entry: the .desktop icon on Linux, the
/// shortcut's or bundle's icon on Windows and macOS. Null when there is none.
QIcon entryIcon(const AppEntry &entry);

/// Full-color icon of an installed app, looked up by display name, desktop id
/// or WM class. Returns a null icon when the app is unknown.
QIcon appIcon(const QString &nameOrId);

/// Resolves a .desktop Icon= value to a file path when it names a file,
/// otherwise returns it unchanged (a theme icon name).
QString resolveAppIconPath(const QString &rawIcon, const QString &desktopDir);

} // namespace IconProvider
