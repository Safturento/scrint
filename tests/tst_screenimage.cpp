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
    // Qt on Windows: a 150% monitor at 0,0 (3840 native wide = 2560 logical) leaves a
    // logical gap before the next monitor, which starts at its native x of 3840.
    void nativeLayoutHasNoGap()
    {
        const QList<ScreenGrab> grabs = {solid(QRect(0, 0, 2560, 1440), 1.5, Qt::red),
                                         solid(QRect(3840, 0, 1920, 1080), 1.0, Qt::blue)};
        // Logical 2460..3939 spans the last 100 logical px of A and the first 100 px of B.
        const QImage out = cropViaNative(grabs, QRect(QPoint(2460, 100), QPoint(3939, 199)));
        QCOMPARE(out.size(), QSize(150 + 100, 150)); // native pixels, no transparent band
        QCOMPARE(out.pixelColor(10, 50), QColor(Qt::red));
        QCOMPARE(out.pixelColor(149, 50), QColor(Qt::red));
        QCOMPARE(out.pixelColor(150, 50), QColor(Qt::blue));
        QCOMPARE(out.pixelColor(249, 50), QColor(Qt::blue));
    }
    void nativeSingleScreenScaled()
    {
        const QImage out = cropViaNative({solid(QRect(1920, 0, 2560, 1440), 1.5, Qt::green)}, QRect(2020, 100, 200, 100));
        QCOMPARE(out.size(), QSize(300, 150));
        QCOMPARE(out.pixelColor(299, 149), QColor(Qt::green));
    }
    void outsideScreensIsNull()
    {
        QVERIFY(cropLogical({solid(QRect(0, 0, 100, 100), 1.0, Qt::red)}, QRect(500, 500, 10, 10)).isNull());
    }
};

QTEST_GUILESS_MAIN(TestScreenImage)
#include "tst_screenimage.moc"
