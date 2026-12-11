#include "core/Release.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>

namespace {
QList<int> parts(QString v)
{
    v = v.trimmed();
    if (v.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        v.remove(0, 1);
    v = v.section(QLatin1Char('-'), 0, 0); // ignore pre-release suffixes
    QList<int> out;
    for (const QString& p : v.split(QLatin1Char('.')))
        out << p.toInt();
    while (out.size() < 3)
        out << 0;
    return out;
}
}

int compareVersions(const QString& a, const QString& b)
{
    const QList<int> x = parts(a), y = parts(b);
    for (int i = 0; i < qMax(x.size(), y.size()); ++i) {
        const int xi = i < x.size() ? x[i] : 0;
        const int yi = i < y.size() ? y[i] : 0;
        if (xi != yi)
            return xi < yi ? -1 : 1;
    }
    // Same numbers: a pre-release ("1.0.0-rc1") is older than the release ("1.0.0").
    const bool preA = a.contains(QLatin1Char('-')), preB = b.contains(QLatin1Char('-'));
    if (preA != preB)
        return preA ? -1 : 1;
    return 0;
}

std::optional<ReleaseInfo> parseLatestRelease(const QByteArray& json, const QString& installerPattern)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject())
        return std::nullopt;
    const QJsonObject o = doc.object();
    QString tag = o.value(QStringLiteral("tag_name")).toString();
    if (tag.isEmpty() || o.value(QStringLiteral("draft")).toBool() || o.value(QStringLiteral("prerelease")).toBool())
        return std::nullopt;
    if (tag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        tag.remove(0, 1);
    ReleaseInfo r;
    r.version = tag;
    r.pageUrl = o.value(QStringLiteral("html_url")).toString();
    if (!installerPattern.isEmpty()) {
        const QRegularExpression re(QRegularExpression::wildcardToRegularExpression(installerPattern),
                                    QRegularExpression::CaseInsensitiveOption);
        for (const QJsonValue& v : o.value(QStringLiteral("assets")).toArray()) {
            const QJsonObject a = v.toObject();
            if (!re.match(a.value(QStringLiteral("name")).toString()).hasMatch())
                continue;
            r.installerUrl = a.value(QStringLiteral("browser_download_url")).toString();
            r.installerSize = qint64(a.value(QStringLiteral("size")).toDouble());
            const QString digest = a.value(QStringLiteral("digest")).toString();
            if (digest.startsWith(QLatin1String("sha256:")))
                r.installerSha256 = digest.mid(7).toLower();
            break;
        }
    }
    return r;
}
