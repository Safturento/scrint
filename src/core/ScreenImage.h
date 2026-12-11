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
