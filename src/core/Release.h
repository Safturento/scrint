#pragma once
#include <QByteArray>
#include <QString>
#include <optional>

// < 0 if a is older than b, 0 if equal, > 0 if newer. Accepts "v1.2.3" or "1.2".
int compareVersions(const QString& a, const QString& b);

struct ReleaseInfo {
    QString version;      // without the leading "v"
    QString pageUrl;      // html_url of the release
    QString installerUrl; // empty if no installer for this OS
    qint64 installerSize = 0;
    QString installerSha256; // lowercase hex, empty if GitHub didn't report one
};

// Parses GitHub's /releases/latest JSON. installerPattern is matched against asset names
// (wildcard, e.g. "Scrint-Setup-*.exe"); pass an empty pattern to skip installers.
std::optional<ReleaseInfo> parseLatestRelease(const QByteArray& json, const QString& installerPattern);
