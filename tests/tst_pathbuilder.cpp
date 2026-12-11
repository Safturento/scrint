#include <QtTest>
#include "core/PathBuilder.h"

namespace {
CaptureInfo info(const QString& app, const QString& title)
{
    return {app, title, QDateTime(QDate(2026, 12, 11), QTime(9, 30, 0))};
}
const OsRules W = OsRules::Windows;
}

class TestPathBuilder : public QObject {
    Q_OBJECT
private slots:
    void expandsGreenshotStyle()
    {
        QCOMPARE(expandPattern(QStringLiteral("${app}\\${capturetime:d\"yyyy-MM-dd HH_mm_ss\"}-${title}"),
                               info("Firefox", "Bug 12: crash?"), W),
                 QStringLiteral("Firefox/2026-12-11 09_30_00-Bug 12_ crash_"));
    }
    void expandsPlainFormat()
    {
        QCOMPARE(expandPattern("${capturetime:yyyy}", info("a", "b"), W), QStringLiteral("2026"));
    }
    void blankTitleFallsBack()
    {
        QCOMPARE(expandPattern("${title}", info("a", ""), W), QStringLiteral("Unknown"));
        QCOMPARE(expandPattern("${title}", info("a", "   "), W), QStringLiteral("Unknown"));
        QCOMPARE(expandPattern("${app}/x", info("", "t"), W), QStringLiteral("Unknown/x"));
    }
    void onlyInvalidChars()
    {
        QCOMPARE(expandPattern("${title}", info("a", "???"), W), QStringLiteral("___"));
        QCOMPARE(expandPattern("${title}", info("a", "..."), W), QStringLiteral("Unknown"));
    }
    void reservedName()
    {
        QCOMPARE(expandPattern("${title}", info("a", "CON"), W), QStringLiteral("CON_"));
        QCOMPARE(expandPattern("${title}", info("a", "nul.txt"), W), QStringLiteral("nul_.txt"));
        QCOMPARE(expandPattern("${title}", info("a", "COM1"), W), QStringLiteral("COM1_"));
    }
    void longComponentCapped()
    {
        QCOMPARE(expandPattern("${title}", info("a", QString(300, 'x')), W).size(), 100);
    }
    void slashInTitleDoesNotMakeFolders()
    {
        QCOMPARE(expandPattern("${app}/${title}", info("a", "x/y\\z"), W), QStringLiteral("a/x_y_z"));
    }
    void posixAllowsColon()
    {
        QCOMPARE(expandPattern("${title}", info("a", "a:b"), OsRules::Posix), QStringLiteral("a:b"));
        QCOMPARE(expandPattern("${title}", info("a", "a/b"), OsRules::Posix), QStringLiteral("a_b"));
    }
    void uniqueSuffix()
    {
        const QStringList taken = {"M:/Shots/x.png", "M:/Shots/x (2).png"};
        const QString p = buildFilePath("M:\\Shots\\", "${title}", info("a", "x"), "png", W,
                                        [&](const QString& s) { return taken.contains(s); });
        QCOMPARE(p, QStringLiteral("M:/Shots/x (3).png"));
    }
    void totalLengthCapped()
    {
        const QString dir = "C:/" + QString(200, 'd');
        const QString p = buildFilePath(dir, "${app}/${title}", info("Firefox", QString(150, 't')), "png", W,
                                        [](const QString&) { return false; });
        QVERIFY2(p.size() <= 250, qPrintable(QString::number(p.size())));
        QVERIFY(p.endsWith(".png"));
        QVERIFY(p.startsWith(dir + "/Firefox/"));
    }
    void unknownVariableLeftLiteral()
    {
        QCOMPARE(expandPattern("${foo}", info("a", "b"), W), QStringLiteral("${foo}"));
    }
    void shortTitleDropsAppSuffix()
    {
        QCOMPARE(shortTitle(QString::fromUtf8("Instagram • Messages — Firefox Developer Edition"), "Firefox Developer Edition"),
                 QString::fromUtf8("Instagram • Messages"));
        QCOMPARE(shortTitle("Example page - Mozilla Firefox", "Firefox"), QStringLiteral("Example page"));
        QCOMPARE(shortTitle("Visual Studio Code - main.cpp - scrint", "Visual Studio Code"), QStringLiteral("main.cpp - scrint"));
        QCOMPARE(shortTitle("README.md - gedit", "gedit"), QStringLiteral("README.md"));
    }
    void shortTitleKeepsMiddleAndFallbacks()
    {
        QCOMPARE(shortTitle("a - Firefox - b", "Firefox"), QStringLiteral("a - Firefox - b"));
        QCOMPARE(shortTitle("Firefox", "Firefox"), QStringLiteral("Firefox"));
        QCOMPARE(shortTitle("Mozilla Firefox - Firefox", "Firefox"), QStringLiteral("Mozilla Firefox")); // keeps one segment
        QCOMPARE(shortTitle("Notes", ""), QStringLiteral("Notes"));
        QCOMPARE(shortTitle("well-known", "known"), QStringLiteral("well-known")); // hyphen without spaces isn't a separator
    }
    void shortTitleVariable()
    {
        QCOMPARE(expandPattern("${app}/${shorttitle}", info("Firefox", "Page - Mozilla Firefox"), W),
                 QStringLiteral("Firefox/Page"));
        QCOMPARE(expandPattern("${shorttitle}", info("Firefox", ""), W), QStringLiteral("Unknown"));
    }
    void emptyPatternUsesTime()
    {
        QCOMPARE(expandPattern("", info("a", "b"), W), QStringLiteral("2026-12-11 09_30_00"));
    }
};

QTEST_GUILESS_MAIN(TestPathBuilder)
#include "tst_pathbuilder.moc"
