#include <QtTest>
#include "core/ScreenImage.h"

namespace {
ScreenGrab solid(QRect geo, qreal dpr, QColor c)
{
    QImage img(QSize(int(geo.width() * dpr), int(geo.height() * dpr)), QImage::Format_ARGB32_Premultiplied);
    img.fill(c);
    return {geo, dpr, img};
}
}

class TestScreenImage : public QObject {
    Q_OBJECT
private slots:
    void singleScreenScale1()
    {
        QImage img(200, 100, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::black);
        img.setPixelColor(50, 20, Qt::red);
        const QImage out = cropLogical({{QRect(0, 0, 200, 100), 1.0, img}}, QRect(50, 20, 10, 10));
        QCOMPARE(out.size(), QSize(10, 10));
        QCOMPARE(out.pixelColor(0, 0), QColor(Qt::red));
        QCOMPARE(out.pixelColor(1, 1), QColor(Qt::black));
    }
    void singleScreenScale1_5()
    {
        const QImage out = cropLogical({solid(QRect(0, 0, 200, 100), 1.5, Qt::green)}, QRect(10, 10, 100, 50));
        QCOMPARE(out.size(), QSize(150, 75));
        QCOMPARE(out.pixelColor(75, 40), QColor(Qt::green));
    }
    void crossMonitorUsesMaxScale()
    {
        const QList<ScreenGrab> grabs = {solid(QRect(0, 0, 100, 100), 1.0, Qt::red),
                                         solid(QRect(100, 0, 100, 100), 1.5, Qt::blue)};
        const QImage out = cropLogical(grabs, QRect(50, 0, 100, 100));
        QCOMPARE(out.size(), QSize(150, 150));
        QCOMPARE(out.pixelColor(10, 75), QColor(Qt::red));
        QCOMPARE(out.pixelColor(140, 75), QColor(Qt::blue));
    }
    void negativeOriginScreen()
    {
        const QList<ScreenGrab> grabs = {solid(QRect(-100, 0, 100, 100), 1.0, Qt::red),
                                         solid(QRect(0, 0, 100, 100), 1.0, Qt::blue)};
        const QImage out = cropLogical(grabs, QRect(-10, 0, 20, 10));
        QCOMPARE(out.pixelColor(2, 5), QColor(Qt::red));
        QCOMPARE(out.pixelColor(17, 5), QColor(Qt::blue));
    }
    void outsideScreensIsNull()
    {
        QVERIFY(cropLogical({solid(QRect(0, 0, 100, 100), 1.0, Qt::red)}, QRect(500, 500, 10, 10)).isNull());
    }
};

QTEST_GUILESS_MAIN(TestScreenImage)
#include "tst_screenimage.moc"
