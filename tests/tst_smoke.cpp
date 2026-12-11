#include <QtTest>

class Smoke : public QObject {
    Q_OBJECT
private slots:
    void arithmetic() { QCOMPARE(1 + 1, 2); }
};

QTEST_GUILESS_MAIN(Smoke)
#include "tst_smoke.moc"
