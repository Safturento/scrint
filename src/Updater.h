#pragma once
#include "core/Release.h"

#include <QObject>
#include <QPointer>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

// Checks GitHub Releases for a newer Scrint and, on Windows, installs it.
class Updater : public QObject {
    Q_OBJECT
public:
    explicit Updater(QObject* parent = nullptr);

    void setAutomatic(bool enabled); // check now-ish and then daily
    void checkNow(bool userAsked);
    void installAvailable();         // Windows: download + run installer; elsewhere: open release page
    std::optional<ReleaseInfo> available() const { return m_available; }
    bool canInstallInPlace() const;

signals:
    void updateAvailable(const ReleaseInfo& release);
    void upToDate(); // only after a check the user asked for
    void failed(const QString& message, bool userAsked);
    void installing(const QString& version);

private:
    void onCheckFinished(QNetworkReply* reply, bool userAsked);
    void onDownloadFinished(QNetworkReply* reply, const ReleaseInfo& release);

    QNetworkAccessManager* m_net;
    QTimer* m_timer;
    std::optional<ReleaseInfo> m_available;
    QPointer<QNetworkReply> m_check;
    QPointer<QNetworkReply> m_download;
};
