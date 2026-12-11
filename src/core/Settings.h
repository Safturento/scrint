#pragma once
#include <QKeySequence>
#include <QMap>
#include <QString>

class QSettings;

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

    static Settings defaults();
    static Settings load(QSettings& s); // missing keys fall back to defaults
    void save(QSettings& s) const;

    bool operator==(const Settings& o) const;
    bool operator!=(const Settings& o) const { return !(*this == o); }
};
