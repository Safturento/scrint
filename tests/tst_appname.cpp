#include <QtTest>
#include "core/AppName.h"

class TestAppName : public QObject {
    Q_OBJECT
private slots:
    void usesDisplayName() { QCOMPARE(simpleAppName({"firefox", "Firefox", "Some tab"}, {}), QStringLiteral("Firefox")); }
    void fallsBackToProcess() { QCOMPARE(simpleAppName({"notepad++", "", "x"}, {}), QStringLiteral("notepad++")); }
    void aliasOnProcess() { QCOMPARE(simpleAppName({"Code", "Visual Studio Code", ""}, {{"code", "VS Code"}}), QStringLiteral("VS Code")); }
    void aliasWithExe() { QCOMPARE(simpleAppName({"Code", "", ""}, {{"code.exe", "VS Code"}}), QStringLiteral("VS Code")); }
    void aliasOnDisplay() { QCOMPARE(simpleAppName({"x", "Firefox Developer Edition", ""}, {{"firefox developer edition", "Firefox"}}), QStringLiteral("Firefox")); }
    void wslTitle() { QCOMPARE(simpleAppName({"msrdc", "Microsoft Remote Desktop", "README.md - gedit (Ubuntu)"}, {}), QStringLiteral("gedit")); }
    void wslNoDash() { QCOMPARE(simpleAppName({"MSRDC", "", "xeyes (Ubuntu-24.04)"}, {}), QStringLiteral("xeyes")); }
    void wslBlank() { QCOMPARE(simpleAppName({"msrdc", "", ""}, {}), QStringLiteral("WSL")); }
    void allBlank() { QCOMPARE(simpleAppName({"", "  ", ""}, {}), QStringLiteral("Unknown")); }
};

QTEST_GUILESS_MAIN(TestAppName)
#include "tst_appname.moc"
