#pragma once

// Installed applications on Windows and macOS, in the shape AppCatalog uses
// for Linux .desktop entries:
//
//   Windows: Start menu shortcuts (.lnk) that start an .exe.
//            id "chrome.exe", exec "chrome.exe", wmClass "chrome",
//            icon = path of the shortcut.
//   macOS:   .app bundles in the Applications folders.
//            id "com.google.chrome", exec "Google Chrome" (CFBundleExecutable),
//            icon = path of the bundle.

#include "AppCatalog.h"

#include <QList>

namespace PlatformApps {

QList<AppEntry> scan();

} // namespace PlatformApps
