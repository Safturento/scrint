#include <QtTest>
#include "core/CapturePipeline.h"

class TestPipeline : public QObject {
    Q_OBJECT
    QStringList calls;
    QString writtenPath;
    QByteArray writtenFormat;
    int writtenQuality = -1;

    CaptureSinks sinks(bool clipOk, bool fileOk)
    {
        CaptureSinks s;
        s.setClipboard = [this, clipOk](const QImage&) { calls << "clipboard"; return clipOk; };
        s.writeFile = [this, fileOk](const QImage&, const QString& p, const char* f, int q) {
            calls << "file";
            writtenPath = p;
            writtenFormat = f;
            writtenQuality = q;
            return fileOk;
        };
        s.exists = [](const QString&) { return false; };
        return s;
    }
    QImage img() { QImage i(4, 4, QImage::Format_ARGB32); i.fill(Qt::red); return i; }
    CaptureInfo info() { return {"Firefox", "Page", QDateTime(QDate(2026, 12, 11), QTime(9, 30))}; }
    Settings settings()
    {
        Settings s = Settings::defaults();
        s.outputDir = "/shots";
        return s;
    }

private slots:
    void init() { calls.clear(); writtenPath.clear(); }

    void clipboardBeforeFile()
    {
        const auto r = runCapture(img(), info(), {true, true, false}, settings(), sinks(true, true));
        QCOMPARE(calls, QStringList({"clipboard", "file"}));
        QVERIFY(r.ok());
        QCOMPARE(r.filePath, QStringLiteral("/shots/Firefox/2026-12-11 09_30_00-Page.png"));
    }
    void saveFailureKeepsClipboard()
    {
        const auto r = runCapture(img(), info(), {true, true, false}, settings(), sinks(true, false));
        QVERIFY(r.clipboardOk);
        QVERIFY(!r.fileOk);
        QVERIFY(!r.ok());
        QVERIFY(r.error.contains(QDir::toNativeSeparators("/shots")));
    }
    void clipboardOnly()
    {
        const auto r = runCapture(img(), info(), {true, false, false}, settings(), sinks(true, true));
        QCOMPARE(calls, QStringList({"clipboard"}));
        QVERIFY(r.ok());
    }
    void detailedUsesDetailedPattern()
    {
        runCapture(img(), info(), {false, true, true}, settings(), sinks(true, true));
        QCOMPARE(writtenPath, QStringLiteral("/shots/Firefox/Page/2026-12-11 09_30_00-Page.png"));
    }
    void jpgUsesQuality()
    {
        Settings s = settings();
        s.format = "jpg";
        s.jpgQuality = 77;
        runCapture(img(), info(), {false, true, false}, s, sinks(true, true));
        QCOMPARE(writtenFormat, QByteArray("jpg"));
        QCOMPARE(writtenQuality, 77);
        QVERIFY(writtenPath.endsWith(".jpg"));
    }
    void nullImageFails()
    {
        const auto r = runCapture(QImage(), info(), {true, true, false}, settings(), sinks(true, true));
        QVERIFY(!r.ok());
        QVERIFY(calls.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPipeline)
#include "tst_pipeline.moc"
