#pragma once
#include "core/CapturePipeline.h"
#include "core/ScreenImage.h"
#include "core/SelectionModel.h"
#include "core/Settings.h"
#include "platform/Platform.h"

#include <QPointer>
#include <QWidget>

class QScreen;
class SelectionSession;
class SelectionToolbar;

// One frameless window per screen, showing that screen's frozen image.
class SelectionOverlay : public QWidget {
    Q_OBJECT
public:
    SelectionOverlay(SelectionSession* session, QScreen* screen, const ScreenGrab& grab);
    QRect logicalGeometry() const { return m_grab.logicalGeometry; }

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void closeEvent(QCloseEvent*) override;

private:
    void updateCursor(QPoint global);
    QPointer<SelectionSession> m_session;
    ScreenGrab m_grab;
    QImage m_image; // m_grab.image with its device pixel ratio set
};

// Runs one selection: frozen overlays on every screen sharing one SelectionModel.
class SelectionSession : public QObject {
    Q_OBJECT
public:
    SelectionSession(QList<ScreenGrab> grabs, QList<WindowInfo> windows, const Settings& settings,
                     QDateTime captureTime, QObject* parent = nullptr);
    ~SelectionSession() override;

    void start();
    SelectionModel& model() { return m_model; }
    const QList<WindowInfo>& windows() const { return m_windows; }

    void confirm();
    void cancel();
    bool isDone() const { return m_done; }

signals:
    void confirmed(const QImage& image, const CaptureInfo& info, const CaptureOptions& opts);
    void cancelled();
    void ruleChanged(const AppRule& rule); // saved from the toolbar's gear menu

private:
    void onModelChanged();
    void placeToolbar();
    void refreshPreview();
    CaptureInfo currentInfo() const;
    Settings effective() const { return m_settings.effectiveFor(currentInfo().app); }
    void resetToggles();
    void fillRuleMenu();
    void changeRule(const std::function<void(AppRule&)>& change);
    void finish();

    QList<ScreenGrab> m_grabs;
    QList<WindowInfo> m_windows;
    Settings m_settings;
    QDateTime m_time;
    SelectionModel m_model;
    QList<QPointer<SelectionOverlay>> m_overlays;
    QPointer<SelectionToolbar> m_toolbar;
    bool m_done = false;
    bool m_userToggled = false; // toolbar toggles are one-off; don't overwrite the user's picks
    QString m_lastApp;
};
