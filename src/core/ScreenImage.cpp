#include "core/ScreenImage.h"

#include <QPainter>
#include <cmath>

QImage cropLogical(const QList<ScreenGrab>& grabs, const QRect& logicalRect)
{
    const QRect rect = logicalRect.normalized();
    qreal scale = 0;
    for (const ScreenGrab& g : grabs) {
        if (g.logicalGeometry.intersects(rect))
            scale = qMax(scale, g.dpr);
    }
    if (scale <= 0 || rect.isEmpty())
        return {};

    const QSize outSize(int(std::lround(rect.width() * scale)), int(std::lround(rect.height() * scale)));
    QImage out(outSize, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);

    QPainter p(&out);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    for (const ScreenGrab& g : grabs) {
        const QRect part = g.logicalGeometry.intersected(rect);
        if (part.isEmpty())
            continue;
        const QRect local = part.translated(-g.logicalGeometry.topLeft());
        const QRectF src(local.x() * g.dpr, local.y() * g.dpr, local.width() * g.dpr, local.height() * g.dpr);
        const QPoint offset = part.topLeft() - rect.topLeft();
        const QRectF dst(offset.x() * scale, offset.y() * scale, part.width() * scale, part.height() * scale);
        p.drawImage(dst, g.image, src);
    }
    p.end();
    return out;
}

QPoint logicalToNative(const QList<ScreenGrab>& grabs, QPoint p)
{
    const ScreenGrab* best = nullptr;
    qint64 bestDist = -1;
    for (const ScreenGrab& g : grabs) {
        const QRect r = g.logicalGeometry;
        const int dx = p.x() < r.left() ? r.left() - p.x() : (p.x() > r.right() + 1 ? p.x() - r.right() - 1 : 0);
        const int dy = p.y() < r.top() ? r.top() - p.y() : (p.y() > r.bottom() + 1 ? p.y() - r.bottom() - 1 : 0);
        const qint64 d = qint64(dx) * dx + qint64(dy) * dy;
        if (bestDist < 0 || d < bestDist) {
            bestDist = d;
            best = &g;
        }
    }
    if (!best)
        return p;
    const QPoint o = best->logicalGeometry.topLeft();
    return o + QPoint(int(std::lround((p.x() - o.x()) * best->dpr)), int(std::lround((p.y() - o.y()) * best->dpr)));
}

QImage cropViaNative(const QList<ScreenGrab>& grabs, const QRect& logicalRect)
{
    const QRect r = logicalRect.normalized();
    if (r.isEmpty())
        return {};
    QList<ScreenGrab> native;
    for (const ScreenGrab& g : grabs)
        native << ScreenGrab{QRect(g.logicalGeometry.topLeft(), g.image.size()), 1.0, g.image};
    // Map each edge through the screen under the middle of that edge. A rectangle across
    // monitors with different scales then takes its horizontal extent from the monitors at
    // its left and right edges, and its vertical extent from one consistent monitor.
    const int cx = r.left() + r.width() / 2;
    const int cy = r.top() + r.height() / 2;
    const QPoint a(logicalToNative(grabs, QPoint(r.left(), cy)).x(), logicalToNative(grabs, QPoint(cx, r.top())).y());
    const QPoint b(logicalToNative(grabs, QPoint(r.right() + 1, cy)).x(),
                   logicalToNative(grabs, QPoint(cx, r.bottom() + 1)).y());
    return cropLogical(native, QRect(a, b - QPoint(1, 1)));
}

QImage cropForHost(const QList<ScreenGrab>& grabs, const QRect& logicalRect)
{
#ifdef Q_OS_MACOS
    return cropLogical(grabs, logicalRect);
#else
    return cropViaNative(grabs, logicalRect);
#endif
}
