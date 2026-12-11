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
