#pragma once
#include "core/Settings.h"

#include <QObject>
#include <QPointer>

class Notifier;
class QAction;
class Updater;
class QHotkey;
class QLocalServer;
class QSystemTrayIcon;
class SelectionSession;
class SettingsDialog;
struct ScreenGrab;

class App : public QObject {
    Q_OBJECT
public:
    explicit App(QObject* parent = nullptr);
    ~App() override;

    // Returns false if another instance is running (it was asked to open settings).
    bool claimSingleInstance();
    void start();

public slots:
    void captureSelection();
    void captureWindow();
    void openSettings();

private:
    void applyHotkeys();
    void applySettings(const Settings& s);
    QList<ScreenGrab> grabAllScreens() const;

    Settings m_settings;
    QSystemTrayIcon* m_tray = nullptr;
    Notifier* m_notifier = nullptr;
    QHotkey* m_selectionKey = nullptr;
    QHotkey* m_windowKey = nullptr;
    QLocalServer* m_server = nullptr;
    QPointer<SelectionSession> m_session;
    QPointer<SettingsDialog> m_dialog;
    Updater* m_updater = nullptr;
    QAction* m_updateAction = nullptr;
    bool m_lastMessageWasUpdate = false;
};
