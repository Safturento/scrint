#include "ui/SelectionOverlay.h"
#include "ui/SelectionToolbar.h"

#include "core/AppName.h"

#include <QCursor>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QWindow>

namespace {
const QColor kDim(0, 0, 0, 110);
const QColor kAccent(64, 156, 255);

Qt::CursorShape cursorFor(SelectionModel::Handle h)
{
    switch (h) {
    case SelectionModel::Inside: return Qt::SizeAllCursor;
    case SelectionModel::Left:
    case SelectionModel::Right: return Qt::SizeHorCursor;
    case SelectionModel::Top:
    case SelectionModel::Bottom: return Qt::SizeVerCursor;
    case SelectionModel::TopLeft:
    case SelectionModel::BottomRight: return Qt::SizeFDiagCursor;
    case SelectionModel::TopRight:
    case SelectionModel::BottomLeft: return Qt::SizeBDiagCursor;
    case SelectionModel::None: break;
    }
    return Qt::CrossCursor;
}
}

// ---------------- SelectionOverlay ----------------

SelectionOverlay::SelectionOverlay(SelectionSession* session, QScreen* screen, const ScreenGrab& grab)
    : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
    , m_session(session)
    , m_grab(grab)
    , m_image(grab.image)
{
    m_image.setDevicePixelRatio(grab.dpr);
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::CrossCursor);
    setWindowTitle(QStringLiteral("Scrint selection"));
    createWinId();
    if (windowHandle())
        windowHandle()->setScreen(screen);
    setGeometry(grab.logicalGeometry);
}

void SelectionOverlay::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    const QPoint origin = m_grab.logicalGeometry.topLeft();
    p.drawImage(rect(), m_image);

    const SelectionModel& model = m_session->model();
    QRect focus;
    if (model.state() == SelectionModel::State::Idle)
        focus = model.hoverRect();
    else
        focus = model.selection();
    focus.translate(-origin);

    QPainterPath dim;
    dim.addRect(rect());
    if (!focus.isNull()) {
        QPainterPath hole;
        hole.addRect(focus);
        dim = dim.subtracted(hole);
    }
    p.fillPath(dim, kDim);

    if (focus.isNull())
        return;
    if (model.state() == SelectionModel::State::Idle) {
        p.setPen(QPen(kAccent, 2, Qt::DashLine));
        p.drawRect(focus.adjusted(0, 0, -1, -1));
        return;
    }
    p.setPen(QPen(kAccent, 1));
    p.drawRect(focus.adjusted(0, 0, -1, -1));
    if (model.hasSelection()) {
        p.setBrush(Qt::white);
        p.setPen(QPen(kAccent, 1));
        const int s = 7;
        const QList<QPoint> pts = {focus.topLeft(), focus.topRight(), focus.bottomLeft(), focus.bottomRight(),
                                   QPoint(focus.center().x(), focus.top()), QPoint(focus.center().x(), focus.bottom()),
                                   QPoint(focus.left(), focus.center().y()), QPoint(focus.right(), focus.center().y())};
        for (const QPoint& pt : pts)
            p.drawRect(QRect(pt - QPoint(s / 2, s / 2), QSize(s, s)));

        // Size label in the top-left corner of the selection.
        const QRect sel = model.selection();
        const QString size = QStringLiteral("%1 × %2").arg(sel.width()).arg(sel.height());
        QFont f = font();
        f.setPointSizeF(f.pointSizeF() * 0.9);
        p.setFont(f);
        const QRect tr = p.fontMetrics().boundingRect(size).adjusted(-5, -2, 5, 2);
        QRect box(focus.topLeft() + QPoint(0, -tr.height() - 4), tr.size());
        if (box.top() < 0)
            box.moveTop(focus.top() + 4);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(32, 32, 36, 220));
        p.drawRoundedRect(box, 3, 3);
        p.setPen(Qt::white);
        p.drawText(box, Qt::AlignCenter, size);
    }
}

void SelectionOverlay::updateCursor(QPoint global)
{
    setCursor(cursorFor(m_session->model().handleAt(global)));
}

void SelectionOverlay::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::RightButton) {
        m_session->cancel();
        return;
    }
    if (e->button() != Qt::LeftButton)
        return;
    m_session->model().press(e->globalPosition().toPoint());
}

void SelectionOverlay::mouseMoveEvent(QMouseEvent* e)
{
    const QPoint g = e->globalPosition().toPoint();
    m_session->model().move(g);
    if (!(e->buttons() & Qt::LeftButton))
        updateCursor(g);
}

void SelectionOverlay::mouseReleaseEvent(QMouseEvent* e)
{
    if (e->button() != Qt::LeftButton)
        return;
    m_session->model().release(e->globalPosition().toPoint());
    updateCursor(e->globalPosition().toPoint());
}

void SelectionOverlay::mouseDoubleClickEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton && m_session->model().selection().contains(e->globalPosition().toPoint())
        && m_session->model().hasSelection())
        m_session->confirm();
}

void SelectionOverlay::keyPressEvent(QKeyEvent* e)
{
    switch (e->key()) {
    case Qt::Key_Escape:
        m_session->cancel();
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_session->model().hasSelection())
            m_session->confirm();
        return;
    default:
        QWidget::keyPressEvent(e);
    }
}

void SelectionOverlay::closeEvent(QCloseEvent* e)
{
    // Closed by the user (e.g. Alt+F4) rather than by the session: treat as cancel.
    if (m_session && !m_session->isDone())
        m_session->cancel();
    QWidget::closeEvent(e);
}

// ---------------- SelectionSession ----------------

SelectionSession::SelectionSession(QList<ScreenGrab> grabs, QList<WindowInfo> windows, const Settings& settings,
                                   QDateTime captureTime, QObject* parent)
    : QObject(parent)
    , m_grabs(std::move(grabs))
    , m_windows(std::move(windows))
    , m_settings(settings)
    , m_time(std::move(captureTime))
{
    QList<WindowRect> rects;
    for (int i = 0; i < m_windows.size(); ++i)
        rects << WindowRect{m_windows[i].logicalBounds, i};
    m_model.setWindows(rects);
    QList<QRect> screens;
    for (const ScreenGrab& g : m_grabs)
        screens << g.logicalGeometry;
    m_model.setScreens(screens);
    connect(&m_model, &SelectionModel::changed, this, &SelectionSession::onModelChanged);
}

SelectionSession::~SelectionSession()
{
    for (const auto& o : m_overlays) {
        if (o)
            o->close();
    }
}

void SelectionSession::start()
{
    const auto screens = QGuiApplication::screens();
    for (const ScreenGrab& g : m_grabs) {
        QScreen* screen = nullptr;
        for (QScreen* s : screens) {
            if (s->geometry() == g.logicalGeometry)
                screen = s;
        }
        if (!screen)
            continue;
        auto* o = new SelectionOverlay(this, screen, g);
        m_overlays << o;
        o->show();
    }
    // Focus the overlay under the cursor so Enter/Esc work at once.
    const QPoint cursor = QCursor::pos();
    for (const auto& o : m_overlays) {
        if (o && o->logicalGeometry().contains(cursor)) {
            o->raise();
            o->activateWindow();
            o->setFocus();
        }
    }
    m_model.move(cursor); // initial hover highlight
}

CaptureInfo SelectionSession::currentInfo() const
{
    int idx = m_model.selectedWindow();
    if (idx < 0)
        idx = m_model.windowAt(m_model.selection().center());
    CaptureInfo info;
    info.time = m_time;
    if (idx >= 0 && idx < m_windows.size()) {
        info.app = simpleAppName(m_windows[idx].app, m_settings.aliases);
        info.title = m_windows[idx].title;
    }
    return info;
}

void SelectionSession::refreshPreview()
{
    if (m_toolbar)
        m_toolbar->setPathPreview(previewPath(currentInfo(), m_toolbar->detailed(), m_settings));
}

void SelectionSession::placeToolbar()
{
    if (!m_model.hasSelection() || m_model.state() != SelectionModel::State::Selected) {
        if (m_toolbar)
            m_toolbar->hide();
        return;
    }
    const QRect sel = m_model.selection();
    // The overlay holding the selection's bottom-right corner, else the one holding its centre.
    SelectionOverlay* host = nullptr;
    for (const QPoint& pt : {sel.bottomRight(), sel.center(), sel.topLeft()}) {
        for (const auto& o : m_overlays) {
            if (o && o->logicalGeometry().contains(pt)) {
                host = o;
                break;
            }
        }
        if (host)
            break;
    }
    if (!host)
        return;
    if (!m_toolbar) {
        m_toolbar = new SelectionToolbar(host);
        m_toolbar->setToggles(m_settings.clipboardDefault, m_settings.fileDefault, m_settings.detailedDefault);
        connect(m_toolbar, &SelectionToolbar::togglesChanged, this, &SelectionSession::refreshPreview);
        connect(m_toolbar, &SelectionToolbar::confirmRequested, this, &SelectionSession::confirm);
        connect(m_toolbar, &SelectionToolbar::cancelRequested, this, &SelectionSession::cancel);
    } else if (m_toolbar->parentWidget() != host) {
        m_toolbar->setParent(host);
    }
    refreshPreview();
    m_toolbar->adjustSize();

    const QRect screen = host->logicalGeometry();
    const QSize ts = m_toolbar->sizeHint();
    const int gap = 8;
    QPoint pos(sel.right() - ts.width() + 1, sel.bottom() + gap);
    if (pos.y() + ts.height() > screen.bottom())
        pos.setY(sel.top() - gap - ts.height());
    if (pos.y() < screen.top())
        pos.setY(sel.bottom() - gap - ts.height()); // selection fills the screen: sit inside it
    pos.setX(qBound(screen.left() + 4, pos.x(), screen.right() - ts.width() - 4));
    pos.setY(qBound(screen.top() + 4, pos.y(), screen.bottom() - ts.height() - 4));
    m_toolbar->move(pos - screen.topLeft());
    m_toolbar->show();
    m_toolbar->raise();
}

void SelectionSession::onModelChanged()
{
    for (const auto& o : m_overlays) {
        if (o)
            o->update();
    }
    placeToolbar();
}

void SelectionSession::confirm()
{
    if (m_done || !m_model.hasSelection())
        return;
    CaptureOptions opts{m_settings.clipboardDefault, m_settings.fileDefault, m_settings.detailedDefault};
    if (m_toolbar)
        opts = CaptureOptions{m_toolbar->clipboard(), m_toolbar->file(), m_toolbar->detailed()};
    if (!opts.toClipboard && !opts.toFile)
        return;
    const QImage image = cropForHost(m_grabs, m_model.selection());
    const CaptureInfo info = currentInfo();
    finish();
    emit confirmed(image, info, opts);
}

void SelectionSession::cancel()
{
    if (m_done)
        return;
    finish();
    emit cancelled();
}

void SelectionSession::finish()
{
    m_done = true;
    for (const auto& o : m_overlays) {
        if (o)
            o->close();
    }
    m_overlays.clear();
}
