#pragma once
#include <QKeySequence>
#include <QMap>
#include <QString>

#include <QList>
#include <optional>

class QSettings;

// Per-app overrides, matched case-insensitively on the simple app name (${app}).
// Unset fields fall back to the global settings.
struct AppRule {
    QString app;
    std::optional<bool> clipboard;
    std::optional<bool> file;
    std::optional<bool> detailed;
    QString outputDir; // empty = global folder
    QString pattern;   // empty = global pattern

    bool isEmpty() const { return !clipboard && !file && !detailed && outputDir.isEmpty() && pattern.isEmpty(); }
    bool operator==(const AppRule& o) const
    {
        return app == o.app && clipboard == o.clipboard && file == o.file && detailed == o.detailed
            && outputDir == o.outputDir && pattern == o.pattern;
    }
};

struct Settings {
    QString outputDir;
    QString pattern;
    QString detailedPattern;
    QString format; // "png" or "jpg"
    int jpgQuality = 90;

    bool clipboardDefault = true;
    bool fileDefault = true;
    bool detailedDefault = false;

    QKeySequence selectionHotkey;
    QKeySequence windowHotkey;

    bool notifySuccess = false;
    bool notifyFailure = true;
    bool soundSuccess = false;
    bool soundFailure = true;
    QString successSoundPath; // empty = bundled sound
    QString failureSoundPath;

    QMap<QString, QString> aliases; // raw name -> simple name
    bool startWithOs = false;
    bool checkForUpdates = true;
    QList<AppRule> appRules;

    // The name rules are stored under: the app name, or "Unknown" when there is none
    // (matching what ${app} expands to).
    static QString ruleKey(const QString& app);
    // The rule for an app, if any (case-insensitive).
    std::optional<AppRule> ruleFor(const QString& app) const;
    // Replaces (or adds) the rule for rule.app; an empty rule removes it.
    void setRule(const AppRule& rule);
    // These settings with the app's rule applied to the defaults, folder and pattern.
    Settings effectiveFor(const QString& app) const;

    static Settings defaults();
    static Settings load(QSettings& s); // missing keys fall back to defaults
    void save(QSettings& s) const;

    bool operator==(const Settings& o) const;
    bool operator!=(const Settings& o) const { return !(*this == o); }
};
