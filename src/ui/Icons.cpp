#include "ui/Icons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include <cmath>

namespace {
void draw(QPainter& p, Icons::Kind kind, const QColor& c)
{
    QPen pen(c, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    switch (kind) {
    case Icons::Clipboard:
        p.drawRoundedRect(QRectF(5, 5, 14, 16), 2, 2);
        p.setBrush(c);
        p.drawRoundedRect(QRectF(8.5, 3, 7, 4), 1, 1);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(8.5, 12), QPointF(15.5, 12));
        p.drawLine(QPointF(8.5, 16), QPointF(13.5, 16));
        break;
    case Icons::Save: {
        QPainterPath path;
        path.moveTo(4, 4);
        path.lineTo(17, 4);
        path.lineTo(20, 7);
        path.lineTo(20, 20);
        path.lineTo(4, 20);
        path.closeSubpath();
        p.drawPath(path);
        p.drawRect(QRectF(8, 4, 7, 5));
        p.drawRect(QRectF(7, 13, 10, 7));
        break;
    }
    case Icons::Folder: {
        QPainterPath path;
        path.moveTo(3, 7);
        path.lineTo(3, 19);
        path.lineTo(21, 19);
        path.lineTo(21, 8);
        path.lineTo(12, 8);
        path.lineTo(10, 5);
        path.lineTo(3, 5);
        path.closeSubpath();
        p.drawPath(path);
        p.drawLine(QPointF(9, 13.5), QPointF(15, 13.5));
        p.drawLine(QPointF(12, 10.5), QPointF(12, 16.5));
        break;
    }
    case Icons::Confirm:
        pen.setWidthF(2.6);
        p.setPen(pen);
        p.drawPolyline(QPolygonF({QPointF(5, 12.5), QPointF(10, 17.5), QPointF(19, 7)}));
        break;
    case Icons::Cancel:
        pen.setWidthF(2.6);
        p.setPen(pen);
        p.drawLine(QPointF(6, 6), QPointF(18, 18));
        p.drawLine(QPointF(18, 6), QPointF(6, 18));
        break;
    case Icons::Gear: {
        p.drawEllipse(QPointF(12, 12), 3.2, 3.2);
        p.drawEllipse(QPointF(12, 12), 6.5, 6.5);
        for (int i = 0; i < 8; ++i) {
            const double a = i * 3.14159265 / 4;
            p.drawLine(QPointF(12 + 6.5 * std::cos(a), 12 + 6.5 * std::sin(a)),
                       QPointF(12 + 9.5 * std::cos(a), 12 + 9.5 * std::sin(a)));
        }
        break;
    }
    case Icons::App:
        p.drawRect(QRectF(3, 3, 18, 18));
        p.setPen(QPen(c, 2.0, Qt::DashLine));
        p.drawRect(QRectF(7, 7, 10, 10));
        break;
    }
}
}

QIcon Icons::make(Kind kind, const QColor& color)
{
    QIcon icon;
    for (int scale : {1, 2, 3}) {
        QPixmap pm(24 * scale, 24 * scale);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(scale, scale);
        draw(p, kind, color);
        p.end();
        pm.setDevicePixelRatio(scale);
        icon.addPixmap(pm);
    }
    return icon;
}
