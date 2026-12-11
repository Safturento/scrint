#include "App.h"

#include "core/AppName.h"
#include "core/CapturePipeline.h"
#include "core/ScreenImage.h"
#include "platform/Platform.h"
#include "ui/Icons.h"
#include "ui/Notifier.h"
#include "ui/SelectionOverlay.h"
#include "ui/SettingsDialog.h"
#include "Updater.h"

#include <QApplication>
#include <QGuiApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenu>
#include <QScreen>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>
#include <qhotkey.h>
#include <QLoggingCategory>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

Q_LOGGING_CATEGORY(lcApp, "scrint.app")

namespace {
QString serverName() { return QStringLiteral("scrint-") + qEnvironmentVariable("USERNAME", qEnvironmentVariable("USER")); }

}

App::App(QObject* parent)
    : QObject(parent)
{
    QSettings q(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Scrint"), QStringLiteral("Scrint"));
    m_settings = Settings::load(q);
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    m_settings.startWithOs = startWithOsEnabled(); // the installer may have set it
#endif
}

App::~App() = default;

bool App::claimSingleInstance()
{
    QLocalSocket probe;
    probe.connectToServer(serverName());
    if (probe.waitForConnected(300)) {
        probe.write("settings\n");
        probe.waitForBytesWritten(300);
        probe.disconnectFromServer();
        return false;
    }
    QLocalServer::removeServer(serverName());
    m_server = new QLocalServer(this);
    m_server->listen(serverName());
    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket* s = m_server->nextPendingConnection()) {
            connect(s, &QLocalSocket::readyRead, this, [this, s] {
                if (s->readAll().contains("settings"))
                    openSettings();
                s->deleteLater();
            });
        }
    });
    return true;
}

void App::start()
{
    m_tray = new QSystemTrayIcon(Icons::make(Icons::App, QColor(64, 156, 255)), this);
    m_tray->setToolTip(QStringLiteral("Scrint %1").arg(QCoreApplication::applicationVersion()));
    auto* menu = new QMenu;
    // Delay tray-started captures so the closing menu isn't in the frozen image.
    menu->addAction(tr("Capture region or window"), this, [this] { QTimer::singleShot(200, this, &App::captureSelection); });
    menu->addAction(tr("Capture focused window"), this, &App::captureWindow);
    menu->addSeparator();
    m_updater = new Updater(this);
    m_updateAction = menu->addAction(QString(), m_updater, &Updater::installAvailable);
    m_updateAction->setVisible(false);
    menu->addAction(tr("Check for updates"), this, [this] { m_updater->checkNow(true); });
    menu->addAction(tr("Settings…"), this, &App::openSettings);
    menu->addAction(tr("Quit"), qApp, &QCoreApplication::quit);
    m_tray->setContextMenu(menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger)
            QTimer::singleShot(200, this, &App::captureSelection);
    });
    m_tray->show();

    m_notifier = new Notifier(m_tray, this);

    connect(m_updater, &Updater::updateAvailable, this, [this](const ReleaseInfo& r) {
        m_updateAction->setText(m_updater->canInstallInPlace() ? tr("Install update %1").arg(r.version)
                                                               : tr("Download update %1").arg(r.version));
        m_updateAction->setVisible(true);
        m_lastMessageWasUpdate = true;
        m_tray->showMessage(tr("Scrint %1 is available").arg(r.version),
                            m_updater->canInstallInPlace() ? tr("Click here or use the tray menu to install it.")
                                                           : tr("Click here to open the download page."),
                            QSystemTrayIcon::Information, 8000);
    });
    connect(m_updater, &Updater::upToDate, this, [this] {
        m_lastMessageWasUpdate = false;
        m_tray->showMessage(tr("Scrint is up to date"), tr("You have version %1.").arg(QCoreApplication::applicationVersion()),
                            QSystemTrayIcon::Information, 3000);
    });
    connect(m_updater, &Updater::failed, this, [this](const QString& msg, bool userAsked) {
        qWarning("%s", qPrintable(msg));
        if (userAsked) {
            m_lastMessageWasUpdate = false;
            m_tray->showMessage(tr("Update failed"), msg, QSystemTrayIcon::Warning, 6000);
        }
    });
    connect(m_updater, &Updater::installing, this, [this](const QString& v) {
        m_lastMessageWasUpdate = false;
        m_tray->showMessage(tr("Updating Scrint"), tr("Downloading version %1. Scrint will restart by itself.").arg(v),
                            QSystemTrayIcon::Information, 4000);
    });
    // Clicking a capture notification must never start an update.
    connect(m_notifier, &Notifier::messageShown, this, [this] { m_lastMessageWasUpdate = false; });
    connect(m_tray, &QSystemTrayIcon::messageClicked, this, [this] {
        if (m_lastMessageWasUpdate)
            m_updater->installAvailable();
    });
    m_updater->setAutomatic(m_settings.checkForUpdates);
    m_selectionKey = new QHotkey(this);
    m_windowKey = new QHotkey(this);
    connect(m_selectionKey, &QHotkey::activated, this, &App::captureSelection);
    connect(m_windowKey, &QHotkey::activated, this, &App::captureWindow);
    applyHotkeys();
    if (m_settings.startWithOs)
        setStartWithOs(true); // keep the login entry pointing at this executable
}

void App::applyHotkeys()
{
    QStringList failed;
    const auto bind = [&](QHotkey* key, const QKeySequence& seq) {
        key->setRegistered(false);
        if (seq.isEmpty())
            return;
        bool ok = false;
#ifdef Q_OS_WIN
        // QHotkey maps Qt::Key_Print to VK_PRINT, but the PrintScreen key sends VK_SNAPSHOT.
        const QKeyCombination combo = seq[0];
        if (combo.key() == Qt::Key_Print) {
            quint32 mods = 0;
            if (combo.keyboardModifiers() & Qt::AltModifier) mods |= MOD_ALT;
            if (combo.keyboardModifiers() & Qt::ControlModifier) mods |= MOD_CONTROL;
            if (combo.keyboardModifiers() & Qt::ShiftModifier) mods |= MOD_SHIFT;
            if (combo.keyboardModifiers() & Qt::MetaModifier) mods |= MOD_WIN;
            ok = key->setNativeShortcut(QHotkey::NativeShortcut(VK_SNAPSHOT, mods), true);
        } else
#endif
            ok = key->setShortcut(seq, true);
        if (!ok || !key->isRegistered())
            failed << seq.toString(QKeySequence::NativeText);
    };
    bind(m_selectionKey, m_settings.selectionHotkey);
    bind(m_windowKey, m_settings.windowHotkey);
    if (!failed.isEmpty()) {
        const QString msg = tr("Couldn't register %1. It may be used by another app. Change it in Settings.")
                                .arg(failed.join(tr(" and ")));
        qWarning("%s", qPrintable(msg));
        m_notifier->failure(msg, m_settings);
    }
}

QList<ScreenGrab> App::grabAllScreens() const
{
    QList<ScreenGrab> grabs;
    for (QScreen* s : QGuiApplication::screens()) {
        const QPixmap pm = s->grabWindow(0);
        ScreenGrab g;
        g.logicalGeometry = s->geometry();
        g.image = pm.toImage();
        // Use the size we actually got, in case the platform scaled the grab.
        g.dpr = g.logicalGeometry.width() > 0 ? qreal(g.image.width()) / g.logicalGeometry.width() : s->devicePixelRatio();
        if (!g.image.isNull())
            grabs << g;
    }
    return grabs;
}

void App::captureSelection()
{
    if (m_session)
        return; // already selecting
    const QDateTime now = QDateTime::currentDateTime();
    // Grab and list windows before anything of ours appears on screen.
    QList<ScreenGrab> grabs = grabAllScreens();
    QList<WindowInfo> windows = visibleWindows();
    if (grabs.isEmpty()) {
        m_notifier->failure(tr("Couldn't read the screen."), m_settings);
        return;
    }
    m_session = new SelectionSession(std::move(grabs), std::move(windows), m_settings, now, this);
    connect(m_session, &SelectionSession::confirmed, this,
            [this](const QImage& image, const CaptureInfo& info, const CaptureOptions& opts) {
                const Settings e = m_settings.effectiveFor(info.app);
                m_notifier->report(runCapture(image, info, opts, e, CaptureSinks::real()), e);
                m_session->deleteLater();
            });
    connect(m_session, &SelectionSession::cancelled, this, [this] { m_session->deleteLater(); });
    connect(m_session, &SelectionSession::ruleChanged, this, [this](const AppRule& rule) {
        // Only the rule changed: save it without touching hotkeys or login items.
        m_settings.setRule(rule);
        QSettings q(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Scrint"), QStringLiteral("Scrint"));
        m_settings.save(q);
        if (m_dialog)
            m_dialog->setRule(rule); // keep an open Settings window from overwriting it
    });
    m_session->start();
}

void App::captureWindow()
{
    if (m_session)
        return;
    const QDateTime now = QDateTime::currentDateTime();
    const auto window = focusedWindow();
    qCDebug(lcApp) << "window hotkey: focused" << (window ? window->title : QStringLiteral("<none>"))
                   << (window ? window->logicalBounds : QRect());
    if (!window) {
        m_notifier->failure(tr("No focused window to capture."), m_settings);
        return;
    }
    const QImage image = cropForHost(grabAllScreens(), window->logicalBounds);
    const CaptureInfo info{simpleAppName(window->app, m_settings.aliases), window->title, now};
    const Settings e = m_settings.effectiveFor(info.app);
    const CaptureOptions opts{e.clipboardDefault, e.fileDefault, e.detailedDefault};
    const CaptureResult result = runCapture(image, info, opts, e, CaptureSinks::real());
    qCDebug(lcApp) << "window capture:" << result.ok() << result.filePath << result.error;
    m_notifier->report(result, e);
}

void App::openSettings()
{
    if (m_dialog) {
        m_dialog->raise();
        m_dialog->activateWindow();
        return;
    }
    // Hotkeys are released while editing, so pressing them records instead of capturing.
    m_selectionKey->setRegistered(false);
    m_windowKey->setRegistered(false);
    m_dialog = new SettingsDialog(m_settings);
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_dialog, &SettingsDialog::testSound, this,
            [this](bool success, const Settings& s) { m_notifier->playSound(success, s); });
    connect(m_dialog, &QDialog::finished, this, [this](int code) {
        if (code == QDialog::Accepted && m_dialog)
            applySettings(m_dialog->result());
        else
            applyHotkeys();
    });
    m_dialog->show();
    m_dialog->raise();
    m_dialog->activateWindow();
}

void App::applySettings(const Settings& s)
{
    const bool startChanged = s.startWithOs != m_settings.startWithOs;
    m_settings = s;
    QSettings q(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Scrint"), QStringLiteral("Scrint"));
    m_settings.save(q);
    applyHotkeys();
    m_updater->setAutomatic(s.checkForUpdates);
    if (startChanged && !setStartWithOs(s.startWithOs))
        m_notifier->failure(tr("Couldn't change the start-at-sign-in setting."), m_settings);
}
