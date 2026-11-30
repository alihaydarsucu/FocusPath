#pragma once

#include <QString>

// Installs the bundled "FocusPath Tracker" GNOME Shell extension for the
// current user (the same files as extras/gnome-shell). GNOME on Wayland only
// loads a newly installed extension after the user logs out and back in.
namespace TrackerExtension {

constexpr const char *Uuid = "focuspath-tracker@focuspath";

bool isInstalled();

/// Copies the extension and enables it (or pre-enables it for the next
/// login). Returns an empty string on success, otherwise an error message.
QString install();

} // namespace TrackerExtension
