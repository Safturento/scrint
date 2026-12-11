#include "platform/Platform.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#import <AppKit/AppKit.h>
#include <CoreGraphics/CoreGraphics.h>
#include <unistd.h>

namespace {

QString toQ(CFStringRef s) { return s ? QString::fromNSString((__bridge NSString*)s) : QString(); }

// CGWindowList reports global coordinates in points with the origin at the top-left of
// the main display, which matches Qt's logical coordinates on macOS.
QList<WindowInfo> listWindows(pid_t onlyPid)
{
    QList<WindowInfo> out;
    CFArrayRef list = CGWindowListCopyWindowInfo(
        kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    if (!list)
        return out;
    const pid_t self = getpid();
    const CFIndex n = CFArrayGetCount(list);
    for (CFIndex i = 0; i < n; ++i) { // front to back
        auto dict = (CFDictionaryRef)CFArrayGetValueAtIndex(list, i);
        int layer = 0;
        if (auto l = (CFNumberRef)CFDictionaryGetValue(dict, kCGWindowLayer))
            CFNumberGetValue(l, kCFNumberIntType, &layer);
        if (layer != 0)
            continue;
        pid_t pid = 0;
        if (auto p = (CFNumberRef)CFDictionaryGetValue(dict, kCGWindowOwnerPID))
            CFNumberGetValue(p, kCFNumberIntType, &pid);
        if (pid == self || (onlyPid && pid != onlyPid))
            continue;
        CGRect r = CGRectZero;
        if (auto b = (CFDictionaryRef)CFDictionaryGetValue(dict, kCGWindowBounds))
            CGRectMakeWithDictionaryRepresentation(b, &r);
        if (r.size.width < 2 || r.size.height < 2)
            continue;
        WindowInfo w;
        w.logicalBounds = QRect(int(r.origin.x), int(r.origin.y), int(r.size.width), int(r.size.height));
        w.title = toQ((CFStringRef)CFDictionaryGetValue(dict, kCGWindowName));
        NSRunningApplication* app = [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
        w.app.displayName = app.localizedName ? QString::fromNSString(app.localizedName)
                                              : toQ((CFStringRef)CFDictionaryGetValue(dict, kCGWindowOwnerName));
        w.app.processName = app.executableURL ? QString::fromNSString(app.executableURL.lastPathComponent) : QString();
        w.app.windowTitle = w.title;
        out << w;
        if (onlyPid)
            break;
    }
    CFRelease(list);
    return out;
}

QString launchAgentPath()
{
    return QDir::homePath() + QStringLiteral("/Library/LaunchAgents/io.github.safturento.scrint.plist");
}

} // namespace

QList<WindowInfo> visibleWindows()
{
    @autoreleasepool {
        return listWindows(0);
    }
}

std::optional<WindowInfo> focusedWindow()
{
    @autoreleasepool {
        NSRunningApplication* front = NSWorkspace.sharedWorkspace.frontmostApplication;
        if (!front)
            return std::nullopt;
        const auto list = listWindows(front.processIdentifier);
        if (list.isEmpty())
            return std::nullopt;
        return list.first();
    }
}

bool setStartWithOs(bool enable)
{
    const QString path = launchAgentPath();
    if (!enable)
        return !QFile::exists(path) || QFile::remove(path);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    const QString exe = QCoreApplication::applicationFilePath().toHtmlEscaped();
    f.write(QStringLiteral(
                "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                "<plist version=\"1.0\"><dict>\n"
                "<key>Label</key><string>io.github.safturento.scrint</string>\n"
                "<key>ProgramArguments</key><array><string>%1</string></array>\n"
                "<key>RunAtLoad</key><true/>\n"
                "</dict></plist>\n").arg(exe).toUtf8());
    return true;
}

bool startWithOsEnabled() { return QFile::exists(launchAgentPath()); }
