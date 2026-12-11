#include "ui/Notifier.h"

#include <QDir>
#include <QSoundEffect>
#include <QSystemTrayIcon>
#include <QUrl>

Notifier::Notifier(QSystemTrayIcon* tray, QObject* parent)
    : QObject(parent)
    , m_tray(tray)
    , m_success(new QSoundEffect(this))
    , m_failure(new QSoundEffect(this))
{
}

void Notifier::playSound(bool success, const Settings& s)
{
    QSoundEffect* fx = success ? m_success : m_failure;
    const QString custom = success ? s.successSoundPath : s.failureSoundPath;
    const QUrl url = custom.isEmpty()
        ? QUrl(success ? QStringLiteral("qrc:/sounds/success.wav") : QStringLiteral("qrc:/sounds/failure.wav"))
        : QUrl::fromLocalFile(custom);
    if (fx->source() != url)
        fx->setSource(url);
    fx->setVolume(0.6f);
    fx->play();
}

void Notifier::report(const CaptureResult& r, const Settings& s)
{
    if (r.ok()) {
        if (s.soundSuccess)
            playSound(true, s);
        if (s.notifySuccess && m_tray) {
            QStringList parts;
            if (r.clipboardOk)
                parts << tr("Copied to clipboard.");
            if (r.fileOk)
                parts << tr("Saved to %1").arg(QDir::toNativeSeparators(r.filePath));
            m_tray->showMessage(tr("Screenshot captured"), parts.join(QLatin1Char('\n')),
                                QSystemTrayIcon::Information, 3000);
            emit messageShown();
        }
        return;
    }
    QString body = r.error;
    if (r.clipboardOk)
        body += QLatin1Char('\n') + tr("The image is on the clipboard.");
    failure(body, s);
}

void Notifier::failure(const QString& message, const Settings& s)
{
    if (s.soundFailure)
        playSound(false, s);
    if (s.notifyFailure && m_tray) {
        m_tray->showMessage(tr("Screenshot failed"), message, QSystemTrayIcon::Warning, 6000);
        emit messageShown();
    }
}
