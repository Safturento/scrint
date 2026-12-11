#include <QtTest>
#include "core/Release.h"

class TestRelease : public QObject {
    Q_OBJECT
private slots:
    void compares()
    {
        QVERIFY(compareVersions("0.2.0", "0.10.0") < 0);
        QVERIFY(compareVersions("v1.0", "1.0.0") == 0);
        QVERIFY(compareVersions("1.0.1", "1.0") > 0);
        QVERIFY(compareVersions("2.0.0-beta", "1.9.9") > 0);
        QVERIFY(compareVersions("1.0.0-rc1", "1.0.0") < 0);
        QVERIFY(compareVersions("v1.0.0", "1.0.0-rc1") > 0);
    }
    void parsesInstaller()
    {
        const QByteArray json = "{\"tag_name\":\"v0.2.0\",\"html_url\":\"https://github.com/x/y/releases/tag/v0.2.0\", \"draft\":false,\"prerelease\":false,\"assets\":[ {\"name\":\"scrint-macOS.zip\",\"browser_download_url\":\"https://a/mac.zip\",\"size\":10}, {\"name\":\"Scrint-Setup-0.2.0.exe\",\"browser_download_url\":\"https://a/setup.exe\",\"size\":1234, \"digest\":\"sha256:ABCDEF\"}]}";
        const auto r = parseLatestRelease(json, "Scrint-Setup-*.exe");
        QVERIFY(r);
        QCOMPARE(r->version, QStringLiteral("0.2.0"));
        QCOMPARE(r->installerUrl, QStringLiteral("https://a/setup.exe"));
        QCOMPARE(r->installerSize, qint64(1234));
        QCOMPARE(r->installerSha256, QStringLiteral("abcdef"));
    }
    void noInstallerForPattern()
    {
        const auto r = parseLatestRelease("{\"tag_name\":\"v1.0.0\",\"assets\":[]}", "Scrint-Setup-*.exe");
        QVERIFY(r);
        QVERIFY(r->installerUrl.isEmpty());
    }
    void rejectsPrereleaseAndJunk()
    {
        QVERIFY(!parseLatestRelease("{\"tag_name\":\"v1.0.0\",\"prerelease\":true}", ""));
        QVERIFY(!parseLatestRelease("not json", ""));
        QVERIFY(!parseLatestRelease("{\"message\":\"Not Found\"}", ""));
    }
};

QTEST_GUILESS_MAIN(TestRelease)
#include "tst_release.moc"
