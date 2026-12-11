#pragma once
#include "core/CapturePipeline.h"
#include "core/Settings.h"

#include <QObject>

class QSoundEffect;
class QSystemTrayIcon;

// Tray notifications and sounds for capture results.
class Notifier : public QObject {
    Q_OBJECT
public:
    Notifier(QSystemTrayIcon* tray, QObject* parent = nullptr);
    void report(const CaptureResult& result, const Settings& settings);
    void failure(const QString& message, const Settings& settings); // for errors outside a capture
    void playSound(bool success, const Settings& settings);

signals:
    void messageShown(); // any tray balloon from a capture

private:
    QSystemTrayIcon* m_tray;
    QSoundEffect* m_success;
    QSoundEffect* m_failure;
};
