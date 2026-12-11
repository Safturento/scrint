#pragma once
// Helpers shared by the Windows and X11 back ends (not macOS, which reports logical points).
#include "platform/Platform.h"

#include <QGuiApplication>
#include <QScreen>

// Qt keeps each screen's native origin as its logical origin and divides the size by
// the device pixel ratio, so the native rectangle of a screen is (topLeft, size * dpr).
inline QRect screenNativeRect(const QScreen* s)
{
    const QRect g = s->geometry();
    const qreal dpr = s->devicePixelRatio();
    return QRect(g.topLeft(), QSize(int(std::lround(g.width() * dpr)), int(std::lround(g.height() * dpr))));
}

// Maps a native-pixel rectangle to logical coordinates using the screen that holds
// most of it (or the nearest / primary screen).
inline QRect nativeRectToLogical(const QRect& native)
{
    const QScreen* best = nullptr;
    qint64 bestArea = -1;
    for (const QScreen* s : QGuiApplication::screens()) {
        const QRect i = screenNativeRect(s).intersected(native);
        const qint64 area = qint64(i.width()) * i.height();
        if (area > bestArea) {
            bestArea = area;
            best = s;
        }
    }
    if (!best || bestArea <= 0) {
        for (const QScreen* s : QGuiApplication::screens()) {
            if (screenNativeRect(s).contains(native.center())) {
                best = s;
                break;
            }
        }
    }
    if (!best)
        best = QGuiApplication::primaryScreen();
    if (!best)
        return native;
    return nativeToLogical(native, screenNativeRect(best), best->geometry(), best->devicePixelRatio());
}
