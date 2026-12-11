#include "core/AppName.h"

#include <QRegularExpression>

namespace {

QString aliasFor(const QString& key, const QMap<QString, QString>& aliases)
{
    if (key.trimmed().isEmpty())
        return {};
    for (auto it = aliases.cbegin(); it != aliases.cend(); ++it) {
        QString k = it.key().trimmed();
        if (k.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive))
            k.chop(4);
        if (k.compare(key.trimmed(), Qt::CaseInsensitive) == 0)
            return it.value().trimmed();
    }
    return {};
}

// WSLg windows belong to msrdc on Windows; titles look like "README.md - gedit (Ubuntu)".
QString wslAppName(const QString& title)
{
    static const QRegularExpression distro(QStringLiteral("\\s*\\([^()]*\\)\\s*$"));
    QString t = title;
    t.remove(distro);
    const int dash = t.lastIndexOf(QLatin1String(" - "));
    if (dash >= 0)
        t = t.mid(dash + 3);
    t = t.trimmed();
    return t.isEmpty() ? QStringLiteral("WSL") : t;
}

} // namespace

QString simpleAppName(const RawAppInfo& raw, const QMap<QString, QString>& aliases)
{
    for (const QString& key : {raw.processName, raw.displayName}) {
        const QString a = aliasFor(key, aliases);
        if (!a.isEmpty())
            return a;
    }
    if (raw.processName.compare(QLatin1String("msrdc"), Qt::CaseInsensitive) == 0)
        return wslAppName(raw.windowTitle);
    if (!raw.displayName.trimmed().isEmpty())
        return raw.displayName.trimmed();
    if (!raw.processName.trimmed().isEmpty())
        return raw.processName.trimmed();
    return QStringLiteral("Unknown");
}
