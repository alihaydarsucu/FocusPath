#include "MacFocusSource.h"

#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>

namespace {

QString toQString(NSString *s)
{
    return s ? QString::fromNSString(s) : QString();
}

QString focusedWindowTitle(pid_t pid)
{
    if (!AXIsProcessTrusted())
        return {};
    QString title;
    AXUIElementRef app = AXUIElementCreateApplication(pid);
    if (!app)
        return {};
    CFTypeRef window = nullptr;
    if (AXUIElementCopyAttributeValue(app, kAXFocusedWindowAttribute, &window) == kAXErrorSuccess
        && window) {
        CFTypeRef value = nullptr;
        if (AXUIElementCopyAttributeValue(static_cast<AXUIElementRef>(window), kAXTitleAttribute,
                                          &value) == kAXErrorSuccess
            && value) {
            if (CFGetTypeID(value) == CFStringGetTypeID())
                title = QString::fromCFString(static_cast<CFStringRef>(value));
            CFRelease(value);
        }
        CFRelease(window);
    }
    CFRelease(app);
    return title;
}

} // namespace

FocusInfo MacFocusSource::current()
{
    @autoreleasepool {
        NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
        if (!app)
            return {};
        const QString bundleId = toQString(app.bundleIdentifier);
        // The login window is frontmost while the screen is locked.
        if (bundleId == QLatin1String("com.apple.loginwindow"))
            return {};

        FocusInfo info;
        info.appId = bundleId.toLower();                                  // "com.google.chrome"
        info.wmClass = toQString(app.executableURL.lastPathComponent);    // "Google Chrome"
        info.appName = toQString(app.localizedName);
        info.title = focusedWindowTitle(app.processIdentifier);
        if (info.appId.isEmpty())
            info.appId = info.wmClass.toLower();
        return info;
    }
}

bool MacFocusSource::canReadTitles()
{
    return AXIsProcessTrusted();
}

void MacFocusSource::requestTitleAccess()
{
    @autoreleasepool {
        NSDictionary *options = @{(__bridge NSString *)kAXTrustedCheckOptionPrompt: @YES};
        AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)options);
        [NSWorkspace.sharedWorkspace
            openURL:[NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility"]];
    }
}
