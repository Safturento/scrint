#pragma once
#include <QDateTime>
#include <QString>
#include <functional>

struct CaptureInfo {
    QString app;
    QString title;
    QDateTime time;
};

enum class OsRules { Windows, Posix };

// The window title without the app's own name, e.g. "Instagram • Messages — Firefox
// Developer Edition" -> "Instagram • Messages". Drops leading/trailing segments (split on
// " — ", " – ", " - ", " | ") that contain the app name. Returns the full title if that
// would leave nothing.
QString shortTitle(const QString& title, const QString& app);

// Rules for the OS this build runs on.
OsRules hostRules();

// Makes one path component safe for the target OS. Never returns an empty string.
QString sanitizeComponent(const QString& s, OsRules rules);

// Expands ${app}, ${title} and ${capturetime:<fmt>} in a pattern. Both '/' and '\'
// separate folders. Returns a '/'-separated relative path with no extension, where
// every component is sanitized (so a '/' inside a title never creates a folder).
QString expandPattern(const QString& pattern, const CaptureInfo& info, OsRules rules);

// Joins outputDir and the expanded pattern, adds ".<extension>", keeps the total
// length within OS limits and appends " (2)", " (3)" ... while exists() says taken.
QString buildFilePath(const QString& outputDir, const QString& pattern, const CaptureInfo& info,
                      const QString& extension, OsRules rules,
                      const std::function<bool(const QString&)>& exists);
