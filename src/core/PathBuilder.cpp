#include "core/PathBuilder.h"

#include <QRegularExpression>
#include <QStringList>

namespace {

constexpr int kMaxComponent = 100;
constexpr int kMaxWindowsPath = 250;
const QString kFallback = QStringLiteral("Unknown");

bool isReservedWindowsName(const QString& s)
{
    const QString base = s.section(QLatin1Char('.'), 0, 0).toUpper();
    static const QStringList fixed = {"CON", "PRN", "AUX", "NUL"};
    if (fixed.contains(base))
        return true;
    static const QRegularExpression numbered(QStringLiteral("^(COM|LPT)[1-9]$"));
    return numbered.match(base).hasMatch();
}

QString formatTime(const QDateTime& time, QString fmt)
{
    // Greenshot form: d"yyyy-MM-dd HH_mm_ss"
    static const QRegularExpression greenshot(QStringLiteral("^d\"(.*)\"$"));
    const auto m = greenshot.match(fmt);
    if (m.hasMatch())
        fmt = m.captured(1);
    return time.toString(fmt);
}

QString substitute(const QString& component, const CaptureInfo& info)
{
    static const QRegularExpression var(QStringLiteral("\\$\\{(app|title|shorttitle|capturetime)(?::([^}]*))?\\}"));
    QString out;
    qsizetype last = 0;
    auto it = var.globalMatch(component);
    while (it.hasNext()) {
        const auto m = it.next();
        out += component.mid(last, m.capturedStart() - last);
        const QString name = m.captured(1);
        if (name == QLatin1String("app")) {
            out += info.app.trimmed().isEmpty() ? kFallback : info.app;
        } else if (name == QLatin1String("title")) {
            out += info.title.trimmed().isEmpty() ? kFallback : info.title;
        } else if (name == QLatin1String("shorttitle")) {
            const QString t = shortTitle(info.title, info.app);
            out += t.trimmed().isEmpty() ? kFallback : t;
        } else {
            const QString fmt = m.captured(2).isEmpty() ? QStringLiteral("yyyy-MM-dd HH_mm_ss") : m.captured(2);
            out += formatTime(info.time, fmt);
        }
        last = m.capturedEnd();
    }
    out += component.mid(last);
    return out;
}

// Splits on '/' and '\' but not inside ${...}.
QStringList splitPattern(const QString& pattern)
{
    QStringList parts;
    QString cur;
    int depth = 0;
    for (int i = 0; i < pattern.size(); ++i) {
        const QChar c = pattern.at(i);
        if (c == QLatin1Char('$') && i + 1 < pattern.size() && pattern.at(i + 1) == QLatin1Char('{'))
            ++depth;
        else if (c == QLatin1Char('}') && depth > 0)
            --depth;
        if (depth == 0 && (c == QLatin1Char('/') || c == QLatin1Char('\\'))) {
            parts << cur;
            cur.clear();
        } else {
            cur += c;
        }
    }
    parts << cur;
    parts.removeAll(QString());
    return parts;
}

} // namespace

QString shortTitle(const QString& title, const QString& app)
{
    const QString a = app.trimmed();
    if (a.isEmpty() || title.trimmed().isEmpty())
        return title.trimmed();
    static const QRegularExpression sep(QStringLiteral("\\s+[\u2014\u2013|-]\\s+"));
    QStringList parts;
    QList<QString> seps;
    qsizetype last = 0;
    auto it = sep.globalMatch(title);
    while (it.hasNext()) {
        const auto m = it.next();
        parts << title.mid(last, m.capturedStart() - last);
        seps << m.captured(0);
        last = m.capturedEnd();
    }
    parts << title.mid(last);
    const auto isApp = [&a](const QString& s) { return s.contains(a, Qt::CaseInsensitive); };
    int first = 0, end = int(parts.size());
    while (end - first > 1 && isApp(parts[end - 1]))
        --end;
    while (end - first > 1 && isApp(parts[first]))
        ++first;
    QString out;
    for (int i = first; i < end; ++i) {
        out += parts[i];
        if (i + 1 < end)
            out += seps[i];
    }
    return out.trimmed();
}

OsRules hostRules()
{
#ifdef Q_OS_WIN
    return OsRules::Windows;
#else
    return OsRules::Posix;
#endif
}

QString sanitizeComponent(const QString& input, OsRules rules)
{
    QString s;
    s.reserve(input.size());
    for (const QChar c : input) {
        const bool control = c.unicode() < 32;
        bool bad = control || c == QLatin1Char('/');
        if (rules == OsRules::Windows)
            bad = bad || QStringLiteral("<>:\"\\|?*").contains(c);
        s += bad ? QChar(QLatin1Char('_')) : c;
    }
    s = s.trimmed();
    if (rules == OsRules::Windows) {
        while (s.endsWith(QLatin1Char('.')) || s.endsWith(QLatin1Char(' ')))
            s.chop(1);
    }
    if (s.size() > kMaxComponent)
        s = s.left(kMaxComponent).trimmed();
    if (rules == OsRules::Windows) {
        while (s.endsWith(QLatin1Char('.')) || s.endsWith(QLatin1Char(' ')))
            s.chop(1);
    }
    if (s.isEmpty() || s == QLatin1String(".") || s == QLatin1String(".."))
        return kFallback;
    if (rules == OsRules::Windows && isReservedWindowsName(s)) {
        const int dot = s.indexOf(QLatin1Char('.'));
        if (dot < 0)
            s += QLatin1Char('_');
        else
            s.insert(dot, QLatin1Char('_'));
    }
    return s;
}

QString expandPattern(const QString& pattern, const CaptureInfo& info, OsRules rules)
{
    QStringList out;
    for (const QString& part : splitPattern(pattern))
        out << sanitizeComponent(substitute(part, info), rules);
    if (out.isEmpty())
        out << sanitizeComponent(substitute(QStringLiteral("${capturetime}"), info), rules);
    return out.join(QLatin1Char('/'));
}

QString buildFilePath(const QString& outputDir, const QString& pattern, const CaptureInfo& info,
                      const QString& extension, OsRules rules,
                      const std::function<bool(const QString&)>& exists)
{
    QString dir = QString(outputDir).replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (dir.size() > 1 && dir.endsWith(QLatin1Char('/')))
        dir.chop(1);

    QStringList parts = expandPattern(pattern, info, rules).split(QLatin1Char('/'));
    const QString ext = QLatin1Char('.') + extension;
    const int reserveForSuffix = 6; // " (99)"

    if (rules == OsRules::Windows) {
        // Shorten from the last component backwards until it fits.
        auto total = [&] { return dir.size() + 1 + parts.join(QLatin1Char('/')).size() + ext.size() + reserveForSuffix; };
        for (int i = parts.size() - 1; i >= 0 && total() > kMaxWindowsPath; --i) {
            const int excess = total() - kMaxWindowsPath;
            const int keep = qMax(1, int(parts[i].size()) - excess);
            parts[i] = sanitizeComponent(parts[i].left(keep), rules);
        }
    }

    const QString stem = dir + QLatin1Char('/') + parts.join(QLatin1Char('/'));
    QString candidate = stem + ext;
    for (int n = 2; exists && exists(candidate); ++n)
        candidate = stem + QStringLiteral(" (%1)").arg(n) + ext;
    return candidate;
}
