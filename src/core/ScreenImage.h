#pragma once
#include <QImage>
#include <QList>
#include <QRect>

struct ScreenGrab {
    QRect logicalGeometry; // screen geometry in Qt virtual-desktop coordinates
    qreal dpr = 1.0;       // device pixel ratio of that screen
    QImage image;          // native pixels: logicalGeometry.size() * dpr
};

// Crops a logical rectangle out of per-screen grabs. The result is rendered at the
// highest dpr among the screens the rectangle touches. Returns a null image if the
// rectangle touches no screen.
QImage cropLogical(const QList<ScreenGrab>& grabs, const QRect& logicalRect);

// Maps a logical point to native pixels using the screen that contains it (or the
// nearest one). Native layout: each screen keeps its logical origin and spans
// size * dpr pixels, which is how Qt lays out screens on Windows and X11.
QPoint logicalToNative(const QList<ScreenGrab>& grabs, QPoint logical);

// Crops using the native layout, so a rectangle across monitors with different
// scales has no gaps and keeps every monitor's own pixels.
QImage cropViaNative(const QList<ScreenGrab>& grabs, const QRect& logicalRect);

// cropViaNative on Windows and X11; cropLogical on macOS, whose points are contiguous.
QImage cropForHost(const QList<ScreenGrab>& grabs, const QRect& logicalRect);
