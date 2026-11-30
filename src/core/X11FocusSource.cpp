#include "X11FocusSource.h"

#include <QCoreApplication>

#include "AppCatalog.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

X11FocusSource::X11FocusSource()
{
    m_display = XOpenDisplay(nullptr);
    if (!m_display)
        return;

    // A window can disappear between reading _NET_ACTIVE_WINDOW and querying
    // it; ignore those BadWindow errors instead of aborting the process.
    XSetErrorHandler([](Display *, XErrorEvent *) { return 0; });

    m_root = DefaultRootWindow(m_display);
    m_atomActive    = XInternAtom(m_display, "_NET_ACTIVE_WINDOW", True);
    m_atomNetWmName = XInternAtom(m_display, "_NET_WM_NAME", False);
    m_atomUtf8      = XInternAtom(m_display, "UTF8_STRING", False);
}

X11FocusSource::~X11FocusSource()
{
    if (m_display)
        XCloseDisplay(m_display);
}

QString X11FocusSource::problem() const
{
    return m_display ? QString()
                     : QCoreApplication::translate("FocusSource", "Could not connect to the X11 display.");
}

FocusInfo X11FocusSource::current()
{
    FocusInfo info;
    const XWindow w = activeWindow();
    if (!w)
        return info;

    XWindowAttributes attr;
    if (!XGetWindowAttributes(m_display, w, &attr) || attr.map_state != IsViewable)
        return info;

    info.wmClass = windowClass(w);
    // Same human-readable name GNOME would report ("Belge Görüntüleyici",
    // not "Evince"), resolved from the installed .desktop entries.
    info.appName = AppCatalog::instance().displayName(QString(), info.wmClass);
    info.title = windowTitle(w);
    return info;
}

XWindow X11FocusSource::activeWindow() const
{
    if (!m_display || m_atomActive == None)
        return 0;

    Atom actualType;
    int actualFormat;
    unsigned long nItems = 0, bytesAfter = 0;
    unsigned char *prop = nullptr;

    if (XGetWindowProperty(m_display, m_root, m_atomActive, 0, 1, False, AnyPropertyType,
                           &actualType, &actualFormat, &nItems, &bytesAfter, &prop) != Success
        || nItems == 0 || !prop) {
        if (prop)
            XFree(prop);
        return 0;
    }
    const XWindow w = *reinterpret_cast<Window *>(prop);
    XFree(prop);
    return w;
}

QString X11FocusSource::windowTitle(XWindow w) const
{
    Atom actualType;
    int actualFormat;
    unsigned long nItems = 0, bytesAfter = 0;
    unsigned char *prop = nullptr;

    if (XGetWindowProperty(m_display, w, m_atomNetWmName, 0, 1024, False, m_atomUtf8,
                           &actualType, &actualFormat, &nItems, &bytesAfter, &prop) == Success
        && prop) {
        const QString title = QString::fromUtf8(reinterpret_cast<char *>(prop), int(nItems));
        XFree(prop);
        return title;
    }

    char *name = nullptr;
    if (XFetchName(m_display, w, &name) && name) {
        const QString title = QString::fromLocal8Bit(name);
        XFree(name);
        return title;
    }
    return {};
}

QString X11FocusSource::windowClass(XWindow w) const
{
    XClassHint hint{};
    if (!XGetClassHint(m_display, w, &hint))
        return {};
    const QString cls = hint.res_class ? QString::fromLocal8Bit(hint.res_class) : QString();
    if (hint.res_name)
        XFree(hint.res_name);
    if (hint.res_class)
        XFree(hint.res_class);
    return cls;
}
