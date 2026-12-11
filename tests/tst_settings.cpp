#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "core/Settings.h"

class TestSettings : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString ini(const char* name) { return dir.filePath(QString::fromLatin1(name)); }
private slots:
    void defaultsMatchSpec()
    {
        const Settings d = Settings::defaults();
        QVERIFY(d.outputDir.endsWith("Screenshots"));
        QCOMPARE(d.pattern, QStringLiteral("${app}/${capturetime:yyyy-MM-dd HH_mm_ss}-${title}"));
        QCOMPARE(d.detailedPattern, QStringLiteral("${app}/${shorttitle}/${capturetime:yyyy-MM-dd HH_mm_ss}-${shorttitle}"));
        QCOMPARE(d.format, QStringLiteral("png"));
        QCOMPARE(d.jpgQuality, 90);
        QVERIFY(d.clipboardDefault && d.fileDefault && !d.detailedDefault);
        QCOMPARE(d.selectionHotkey, QKeySequence(Qt::Key_Print));
        QCOMPARE(d.windowHotkey, QKeySequence(Qt::ALT | Qt::Key_Print));
        QVERIFY(!d.notifySuccess && d.notifyFailure && !d.soundSuccess && d.soundFailure);
        QVERIFY(!d.startWithOs);
        QVERIFY(d.checkForUpdates);
    }
    void roundTrip()
    {
        Settings s = Settings::defaults();
        s.outputDir = "M:/Screenshots";
        s.pattern = "${app}/${title}";
        s.detailedPattern = "${app}/${title}/x";
        s.format = "jpg";
        s.jpgQuality = 75;
        s.clipboardDefault = false;
        s.fileDefault = false;
        s.detailedDefault = true;
        s.selectionHotkey = QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S);
        s.windowHotkey = QKeySequence(Qt::CTRL | Qt::Key_Print);
        s.notifySuccess = true;
        s.notifyFailure = false;
        s.soundSuccess = true;
        s.soundFailure = false;
        s.successSoundPath = "C:/a.wav";
        s.failureSoundPath = "C:/b.wav";
        s.aliases = {{"code.exe", "VS Code"}, {"Firefox Developer Edition", "Firefox"}};
        s.startWithOs = true;
        s.checkForUpdates = false;
        {
            QSettings q(ini("rt.ini"), QSettings::IniFormat);
            s.save(q);
        }
        QSettings q(ini("rt.ini"), QSettings::IniFormat);
        QCOMPARE(Settings::load(q), s);
    }
    void clearedHotkeyStaysCleared()
    {
        Settings s = Settings::defaults();
        s.windowHotkey = QKeySequence();
        {
            QSettings q(ini("cleared.ini"), QSettings::IniFormat);
            s.save(q);
        }
        QSettings q(ini("cleared.ini"), QSettings::IniFormat);
        const Settings loaded = Settings::load(q);
        QVERIFY(loaded.windowHotkey.isEmpty());
        QCOMPARE(loaded.selectionHotkey, QKeySequence(Qt::Key_Print));
    }
    void appRulesRoundTrip()
    {
        Settings s = Settings::defaults();
        AppRule ff;
        ff.app = "Firefox";
        ff.file = false;
        ff.outputDir = "D:/Web";
        AppRule code;
        code.app = "VS Code";
        code.detailed = true;
        code.pattern = "${app}/${title}";
        s.appRules = {ff, code};
        {
            QSettings q(ini("rules.ini"), QSettings::IniFormat);
            s.save(q);
        }
        QSettings q(ini("rules.ini"), QSettings::IniFormat);
        QCOMPARE(Settings::load(q).appRules, s.appRules);
    }
    void effectiveForAppliesRule()
    {
        Settings s = Settings::defaults();
        AppRule ff;
        ff.app = "Firefox";
        ff.clipboard = false;
        ff.outputDir = "D:/Web";
        s.setRule(ff);
        const Settings e = s.effectiveFor("firefox");
        QVERIFY(!e.clipboardDefault);
        QVERIFY(e.fileDefault); // untouched
        QCOMPARE(e.outputDir, QStringLiteral("D:/Web"));
        QCOMPARE(e.pattern, s.pattern);
        QCOMPARE(s.effectiveFor("Notepad").outputDir, s.outputDir);
    }
    void blankAppUsesUnknownRule()
    {
        Settings s = Settings::defaults();
        AppRule r;
        r.app = "";
        r.file = false;
        s.setRule(r);
        QCOMPARE(s.appRules.first().app, QStringLiteral("Unknown"));
        QVERIFY(!s.effectiveFor("").fileDefault);
        QVERIFY(!s.effectiveFor("Unknown").fileDefault);
    }
    void setRuleReplacesAndRemoves()
    {
        Settings s = Settings::defaults();
        AppRule r;
        r.app = "Firefox";
        r.file = false;
        s.setRule(r);
        r.app = "FIREFOX";
        r.file = true;
        s.setRule(r);
        QCOMPARE(s.appRules.size(), 1);
        QCOMPARE(s.appRules[0].file, std::optional<bool>(true));
        s.setRule(AppRule{"firefox", {}, {}, {}, {}, {}});
        QVERIFY(s.appRules.isEmpty());
    }
    void missingKeysUseDefaults()
    {
        QSettings q(ini("empty.ini"), QSettings::IniFormat);
        QCOMPARE(Settings::load(q), Settings::defaults());
    }
    void oldDetailedDefaultIsMigrated()
    {
        QSettings q(ini("old.ini"), QSettings::IniFormat);
        q.setValue("output/detailedPattern", "${app}/${title}/${capturetime:yyyy-MM-dd HH_mm_ss}-${title}");
        QCOMPARE(Settings::load(q).detailedPattern, Settings::defaults().detailedPattern);
        q.setValue("output/detailedPattern", "${app}/${title}/custom");
        QCOMPARE(Settings::load(q).detailedPattern, QStringLiteral("${app}/${title}/custom")); // custom stays
    }
    void badFormatFallsBack()
    {
        QSettings q(ini("bad.ini"), QSettings::IniFormat);
        q.setValue("output/format", "gif");
        QCOMPARE(Settings::load(q).format, QStringLiteral("png"));
    }
};

QTEST_GUILESS_MAIN(TestSettings)
#include "tst_settings.moc"
