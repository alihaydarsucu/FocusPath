#pragma once

// macOS: the frontmost app from NSWorkspace. The focused window's title
// comes from the Accessibility API, which needs the user's permission
// (System Settings > Privacy & Security > Accessibility). Without it,
// tracking still works per app; titles are left empty.

#include "FocusSource.h"

class MacFocusSource : public FocusSource {
public:
    FocusInfo current() override;
    Status status() const override { return Status::Ok; }
    QString problem() const override { return {}; }
    QString name() const override { return QStringLiteral("macos"); }

    /// True when FocusPath may read window titles.
    static bool canReadTitles();
    /// Shows the system prompt and opens the Accessibility settings pane.
    static void requestTitleAccess();
};
