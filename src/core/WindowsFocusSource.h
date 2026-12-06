#pragma once

// Windows: the foreground window, its title and the executable of the
// process that owns it. Polled on every tracker tick; each call is a handful
// of cheap Win32 calls.

#include "FocusSource.h"

class WindowsFocusSource : public FocusSource {
public:
    FocusInfo current() override;
    Status status() const override { return Status::Ok; }
    QString problem() const override { return {}; }
    QString name() const override { return QStringLiteral("windows"); }
};
