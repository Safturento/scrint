#include "core/Settings.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

Settings Settings::defaults()
{
    Settings s;
    QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (pictures.isEmpty())
        pictures = QDir::homePath();
    s.outputDir = QDir(pictures).filePath(QStringLiteral("Screenshots"));
    s.pattern = QStringLiteral("${app}/${capturetime:yyyy-MM-dd HH_mm_ss}-${title}");
    s.detailedPattern = QStringLiteral("${app}/${shorttitle}/${capturetime:yyyy-MM-dd HH_mm_ss}-${shorttitle}");
    s.format = QStringLiteral("png");
    s.jpgQuality = 90;
    s.clipboardDefault = true;
    s.fileDefault = true;
    s.detailedDefault = false;
    s.selectionHotkey = QKeySequence(Qt::Key_Print);
    s.windowHotkey = QKeySequence(Qt::ALT | Qt::Key_Print);
    s.notifySuccess = false;
    s.notifyFailure = true;
    s.soundSuccess = false;
    s.soundFailure = true;
    s.startWithOs = false;
    s.checkForUpdates = true;
    return s;
}

Settings Settings::load(QSettings& q)
{
    const Settings d = defaults();
    Settings s;
    s.outputDir = q.value("output/dir", d.outputDir).toString();
    s.pattern = q.value("output/pattern", d.pattern).toString();
    s.detailedPattern = q.value("output/detailedPattern", d.detailedPattern).toString();
    // 0.2.x default repeated the app name inside the nested folder; move it to the new default.
    if (s.detailedPattern == QLatin1String("${app}/${title}/${capturetime:yyyy-MM-dd HH_mm_ss}-${title}"))
        s.detailedPattern = d.detailedPattern;
    s.format = q.value("output/format", d.format).toString().toLower();
    if (s.format != QLatin1String("png") && s.format != QLatin1String("jpg"))
        s.format = d.format;
    s.jpgQuality = qBound(1, q.value("output/jpgQuality", d.jpgQuality).toInt(), 100);
    s.clipboardDefault = q.value("selection/clipboard", d.clipboardDefault).toBool();
    s.fileDefault = q.value("selection/file", d.fileDefault).toBool();
    s.detailedDefault = q.value("selection/detailed", d.detailedDefault).toBool();
    s.selectionHotkey = QKeySequence::fromString(
        q.value("hotkeys/selection", d.selectionHotkey.toString(QKeySequence::PortableText)).toString(),
        QKeySequence::PortableText);
    s.windowHotkey = QKeySequence::fromString(
        q.value("hotkeys/window", d.windowHotkey.toString(QKeySequence::PortableText)).toString(),
        QKeySequence::PortableText);
    s.notifySuccess = q.value("notify/success", d.notifySuccess).toBool();
    s.notifyFailure = q.value("notify/failure", d.notifyFailure).toBool();
    s.soundSuccess = q.value("sound/success", d.soundSuccess).toBool();
    s.soundFailure = q.value("sound/failure", d.soundFailure).toBool();
    s.successSoundPath = q.value("sound/successPath").toString();
    s.failureSoundPath = q.value("sound/failurePath").toString();
    const int n = q.beginReadArray("aliases");
    for (int i = 0; i < n; ++i) {
        q.setArrayIndex(i);
        const QString from = q.value("from").toString();
        if (!from.isEmpty())
            s.aliases.insert(from, q.value("to").toString());
    }
    q.endArray();
    s.startWithOs = q.value("general/startWithOs", d.startWithOs).toBool();
    s.checkForUpdates = q.value("general/checkForUpdates", d.checkForUpdates).toBool();
    const auto tri = [&q](const char* key) -> std::optional<bool> {
        const QString v = q.value(key).toString();
        if (v == QLatin1String("on"))
            return true;
        if (v == QLatin1String("off"))
            return false;
        return std::nullopt;
    };
    const int rules = q.beginReadArray("appRules");
    for (int i = 0; i < rules; ++i) {
        q.setArrayIndex(i);
        AppRule r;
        r.app = q.value("app").toString().trimmed();
        r.clipboard = tri("clipboard");
        r.file = tri("file");
        r.detailed = tri("detailed");
        r.outputDir = q.value("folder").toString();
        r.pattern = q.value("pattern").toString();
        if (!r.app.isEmpty() && !r.isEmpty())
            s.appRules << r;
    }
    q.endArray();
    return s;
}

void Settings::save(QSettings& q) const
{
    q.setValue("output/dir", outputDir);
    q.setValue("output/pattern", pattern);
    q.setValue("output/detailedPattern", detailedPattern);
    q.setValue("output/format", format);
    q.setValue("output/jpgQuality", jpgQuality);
    q.setValue("selection/clipboard", clipboardDefault);
    q.setValue("selection/file", fileDefault);
    q.setValue("selection/detailed", detailedDefault);
    q.setValue("hotkeys/selection", selectionHotkey.toString(QKeySequence::PortableText));
    q.setValue("hotkeys/window", windowHotkey.toString(QKeySequence::PortableText));
    q.setValue("notify/success", notifySuccess);
    q.setValue("notify/failure", notifyFailure);
    q.setValue("sound/success", soundSuccess);
    q.setValue("sound/failure", soundFailure);
    q.setValue("sound/successPath", successSoundPath);
    q.setValue("sound/failurePath", failureSoundPath);
    q.remove("aliases");
    q.beginWriteArray("aliases", int(aliases.size()));
    int i = 0;
    for (auto it = aliases.cbegin(); it != aliases.cend(); ++it, ++i) {
        q.setArrayIndex(i);
        q.setValue("from", it.key());
        q.setValue("to", it.value());
    }
    q.endArray();
    q.setValue("general/startWithOs", startWithOs);
    q.setValue("general/checkForUpdates", checkForUpdates);
    const auto tri = [](const std::optional<bool>& v) {
        return v ? QString::fromLatin1(*v ? "on" : "off") : QString();
    };
    q.remove("appRules");
    q.beginWriteArray("appRules", int(appRules.size()));
    for (int i = 0; i < appRules.size(); ++i) {
        q.setArrayIndex(i);
        const AppRule& r = appRules[i];
        q.setValue("app", r.app);
        q.setValue("clipboard", tri(r.clipboard));
        q.setValue("file", tri(r.file));
        q.setValue("detailed", tri(r.detailed));
        q.setValue("folder", r.outputDir);
        q.setValue("pattern", r.pattern);
    }
    q.endArray();
    q.sync();
}

bool Settings::operator==(const Settings& o) const
{
    return outputDir == o.outputDir && pattern == o.pattern && detailedPattern == o.detailedPattern
        && format == o.format && jpgQuality == o.jpgQuality && clipboardDefault == o.clipboardDefault
        && fileDefault == o.fileDefault && detailedDefault == o.detailedDefault
        && selectionHotkey == o.selectionHotkey && windowHotkey == o.windowHotkey
        && notifySuccess == o.notifySuccess && notifyFailure == o.notifyFailure
        && soundSuccess == o.soundSuccess && soundFailure == o.soundFailure
        && successSoundPath == o.successSoundPath && failureSoundPath == o.failureSoundPath
        && aliases == o.aliases && startWithOs == o.startWithOs && checkForUpdates == o.checkForUpdates && appRules == o.appRules;
}

QString Settings::ruleKey(const QString& app)
{
    const QString t = app.trimmed();
    return t.isEmpty() ? QStringLiteral("Unknown") : t;
}

std::optional<AppRule> Settings::ruleFor(const QString& app) const
{
    const QString key = ruleKey(app);
    for (const AppRule& r : appRules) {
        if (r.app.compare(key, Qt::CaseInsensitive) == 0)
            return r;
    }
    return std::nullopt;
}

void Settings::setRule(const AppRule& input)
{
    AppRule rule = input;
    rule.app = ruleKey(rule.app);
    for (int i = 0; i < appRules.size(); ++i) {
        if (appRules[i].app.compare(rule.app, Qt::CaseInsensitive) == 0) {
            if (rule.isEmpty())
                appRules.removeAt(i);
            else
                appRules[i] = rule;
            return;
        }
    }
    if (!rule.isEmpty())
        appRules << rule;
}

Settings Settings::effectiveFor(const QString& app) const
{
    Settings s = *this;
    const auto rule = ruleFor(app);
    if (!rule)
        return s;
    if (rule->clipboard)
        s.clipboardDefault = *rule->clipboard;
    if (rule->file)
        s.fileDefault = *rule->file;
    if (rule->detailed)
        s.detailedDefault = *rule->detailed;
    if (!rule->outputDir.isEmpty())
        s.outputDir = rule->outputDir;
    if (!rule->pattern.isEmpty())
        s.pattern = rule->pattern;
    return s;
}
