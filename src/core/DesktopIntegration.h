#pragma once

// Adds an AppImage build of FocusPath to the user's applications menu, and
// takes it out again. A system install (cmake --install, distro package)
// ships its own .desktop file and needs none of this.

#include <QString>

namespace DesktopIntegration {

/// True when running from an AppImage ($APPIMAGE is set by its runtime).
bool isAppImage();

/// True when our menu entry exists in ~/.local/share/applications.
bool isInMenu();

/// Writes the menu entry and the icon, pointing at the current AppImage.
/// Returns an empty string on success, otherwise an error message.
QString addToMenu();

/// Removes the menu entry and the icon.
void removeFromMenu();

/// If the AppImage was moved or renamed since it was added to the menu,
/// points the entry at the new location. Call once at startup.
void refreshIfMoved();

} // namespace DesktopIntegration
