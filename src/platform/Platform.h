#pragma once
#include "core/AppName.h"

#include <QList>
#include <QRect>
#include <QString>
#include <cmath>
#include <optional>

struct WindowInfo {
    QRect logicalBounds; // Qt virtual-desktop coordinates
    QString title;
    RawAppInfo app;
};

// Visible, non-minimized top-level windows, topmost first, excluding Scrint's own.
QList<WindowInfo> visibleWindows();

// The window that has keyboard focus, if the OS will tell us.
std::optional<WindowInfo> focusedWindow();

// Adds or removes Scrint from the OS's login items. Returns false on failure.
bool setStartWithOs(bool enable);

// Whether Scrint is currently in the OS's login items (the installer can also add it).
bool startWithOsEnabled();

// Maps a rectangle in native pixels on one monitor to Qt logical coordinates.
// monitorNative: that monitor's rectangle in native pixels; screenLogical: the matching
// QScreen::geometry(); dpr: QScreen::devicePixelRatio().
inline QRect nativeToLogical(const QRect& nativeRect, const QRect& monitorNative, const QRect& screenLogical, qreal dpr)
{
    const double x = screenLogical.x() + (nativeRect.x() - monitorNative.x()) / dpr;
    const double y = screenLogical.y() + (nativeRect.y() - monitorNative.y()) / dpr;
    const double w = nativeRect.width() / dpr;
    const double h = nativeRect.height() / dpr;
    return QRect(int(std::lround(x)), int(std::lround(y)), int(std::lround(w)), int(std::lround(h)));
}
