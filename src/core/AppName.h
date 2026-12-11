#pragma once
#include <QMap>
#include <QString>

struct RawAppInfo {
    QString processName; // executable base name, no extension
    QString displayName; // FileDescription / localizedName / WM_CLASS
    QString windowTitle;
};

// Simple app name used for ${app}. Never empty.
QString simpleAppName(const RawAppInfo& raw, const QMap<QString, QString>& aliases);
