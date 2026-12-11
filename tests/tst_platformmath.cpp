#include <QtTest>
#include "platform/Platform.h"

class TestPlatformMath : public QObject {
    Q_OBJECT
private slots:
    void nativeToLogicalScale1()
    {
        QCOMPARE(nativeToLogical(QRect(10, 20, 300, 200), QRect(0, 0, 1920, 1080), QRect(0, 0, 1920, 1080), 1.0),
                 QRect(10, 20, 300, 200));
    }
    void nativeToLogicalScale1_5()
    {
        QCOMPARE(nativeToLogical(QRect(2220, 300, 600, 300), QRect(1920, 0, 3840, 2160), QRect(1920, 0, 2560, 1440), 1.5),
                 QRect(2120, 200, 400, 200));
    }
};

QTEST_GUILESS_MAIN(TestPlatformMath)
#include "tst_platformmath.moc"
