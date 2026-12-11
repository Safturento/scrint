#include "Updater.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

namespace {
const char* kLatestUrl = "https://api.github.com/repos/Safturento/scrint/releases/latest";
const char* kUserAgent = "Scrint-updater";
constexpr int kDailyMs = 24 * 60 * 60 * 1000;

QString installerPattern()
{
#ifdef Q_OS_WIN
    return QStringLiteral("Scrint-Setup-*.exe");
#else
    return {};
#endif
}
}

Updater::Updater(QObject* parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
    , m_timer(new QTimer(this))
{
    m_timer->setInterval(kDailyMs);
    connect(m_timer, &QTimer::timeout, this, [this] { checkNow(false); });
}

bool Updater::canInstallInPlace() const
{
#ifdef Q_OS_WIN
    return m_available && !m_available->installerUrl.isEmpty();
#else
    return false;
#endif
}

void Updater::setAutomatic(bool enabled)
{
    if (enabled) {
        if (!m_timer->isActive()) {
            m_timer->start();
            QTimer::singleShot(30 * 1000, this, [this] {
                if (m_timer->isActive())
                    checkNow(false);
            });
        }
    } else {
        m_timer->stop();
    }
}

void Updater::checkNow(bool userAsked)
{
    if (m_check)
        return;
    QNetworkRequest req{QUrl(QString::fromLatin1(kLatestUrl))};
    req.setHeader(QNetworkRequest::UserAgentHeader, QByteArray(kUserAgent));
    req.setRawHeader("Accept", "application/vnd.github+json");
    m_check = m_net->get(req);
    QNetworkReply* reply = m_check;
    connect(reply, &QNetworkReply::finished, this, [this, reply, userAsked] { onCheckFinished(reply, userAsked); });
}

void Updater::onCheckFinished(QNetworkReply* reply, bool userAsked)
{
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 404) { // no releases yet
        if (userAsked)
            emit upToDate();
        return;
    }
    if (reply->error() != QNetworkReply::NoError) {
        emit failed(tr("Couldn't check for updates: %1").arg(reply->errorString()), userAsked);
        return;
    }
    const auto release = parseLatestRelease(reply->readAll(), installerPattern());
    if (!release) {
        emit failed(tr("Couldn't read the update information from GitHub."), userAsked);
        return;
    }
    if (compareVersions(release->version, QCoreApplication::applicationVersion()) > 0) {
        const bool isNew = !m_available || m_available->version != release->version;
        m_available = release;
        if (isNew || userAsked)
            emit updateAvailable(*release);
    } else if (userAsked) {
        emit upToDate();
    }
}

void Updater::installAvailable()
{
    if (!m_available)
        return;
    if (!canInstallInPlace()) {
        QDesktopServices::openUrl(QUrl(m_available->pageUrl));
        return;
    }
    if (m_download)
        return;
    const ReleaseInfo release = *m_available;
    QNetworkRequest req{QUrl(release.installerUrl)};
    req.setHeader(QNetworkRequest::UserAgentHeader, QByteArray(kUserAgent));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    m_download = m_net->get(req);
    QNetworkReply* reply = m_download;
    emit installing(release.version);
    connect(reply, &QNetworkReply::finished, this, [this, reply, release] { onDownloadFinished(reply, release); });
}

void Updater::onDownloadFinished(QNetworkReply* reply, const ReleaseInfo& release)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit failed(tr("Couldn't download the update: %1").arg(reply->errorString()), true);
        return;
    }
    const QByteArray data = reply->readAll();
    if (release.installerSize > 0 && data.size() != release.installerSize) {
        emit failed(tr("The update download was incomplete. Try again later."), true);
        return;
    }
    if (!release.installerSha256.isEmpty()
        && QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex() != release.installerSha256.toLatin1()) {
        emit failed(tr("The update download didn't match its checksum, so it wasn't installed."), true);
        return;
    }
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString path = QDir(dir).filePath(QStringLiteral("Scrint-Setup-%1.exe").arg(release.version));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(data) != data.size()) {
        emit failed(tr("Couldn't save the update to %1.").arg(QDir::toNativeSeparators(path)), true);
        return;
    }
    f.close();
    // The installer closes this copy of Scrint, installs over it and starts the new one.
    const QStringList args = {QStringLiteral("/VERYSILENT"), QStringLiteral("/SUPPRESSMSGBOXES"),
                              QStringLiteral("/NORESTART"), QStringLiteral("/CLOSEAPPLICATIONS")};
    if (!QProcess::startDetached(path, args)) {
        emit failed(tr("Couldn't start the installer."), true);
        return;
    }
    QTimer::singleShot(500, qApp, &QCoreApplication::quit);
}
