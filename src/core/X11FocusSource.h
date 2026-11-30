#pragma once

#include "FocusSource.h"

// Forward-declare X11 types so Xlib's macros (None, Status, Bool...) stay out
// of every file that includes this header.
using XWindow = unsigned long;
using XAtom   = unsigned long;
struct _XDisplay;

// Reads the active window from an X11 window manager (_NET_ACTIVE_WINDOW).
class X11FocusSource : public FocusSource {
public:
    X11FocusSource();
    ~X11FocusSource() override;

    FocusInfo current() override;
    Status status() const override { return m_display ? Status::Ok : Status::Unavailable; }
    QString problem() const override;
    QString name() const override { return QStringLiteral("x11"); }

private:
    XWindow activeWindow() const;
    QString windowTitle(XWindow w) const;
    QString windowClass(XWindow w) const;

    _XDisplay *m_display = nullptr;
    XWindow m_root = 0;
    XAtom m_atomActive = 0;
    XAtom m_atomNetWmName = 0;
    XAtom m_atomUtf8 = 0;
};
