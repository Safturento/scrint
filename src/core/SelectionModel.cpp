#include "core/SelectionModel.h"

#include <QtMath>

namespace {
QRect fromPoints(QPoint a, QPoint b)
{
    return QRect(QPoint(qMin(a.x(), b.x()), qMin(a.y(), b.y())), QPoint(qMax(a.x(), b.x()), qMax(a.y(), b.y())));
}
}

int SelectionModel::windowAt(QPoint p) const
{
    for (const WindowRect& w : m_windows) {
        if (w.rect.contains(p))
            return w.index;
    }
    return -1;
}

QRect SelectionModel::snapTarget(QPoint p, int* windowIndex) const
{
    for (const WindowRect& w : m_windows) {
        if (w.rect.contains(p)) {
            if (windowIndex)
                *windowIndex = w.index;
            return clamp(w.rect);
        }
    }
    if (windowIndex)
        *windowIndex = -1;
    for (const QRect& s : m_screens) {
        if (s.contains(p))
            return s;
    }
    return {};
}

QRect SelectionModel::clamp(QRect r) const
{
    if (m_screens.isEmpty())
        return r;
    QRect bounds;
    for (const QRect& s : m_screens)
        bounds = bounds.united(s);
    r = r.intersected(bounds);
    if (r.width() < 1)
        r.setWidth(1);
    if (r.height() < 1)
        r.setHeight(1);
    return r;
}

SelectionModel::Handle SelectionModel::handleAt(QPoint p) const
{
    if (!hasSelection())
        return None;
    const QRect r = m_selection;
    const int m = HandleMargin;
    if (!r.adjusted(-m, -m, m, m).contains(p))
        return None;
    const bool l = qAbs(p.x() - r.left()) <= m;
    const bool rt = qAbs(p.x() - r.right()) <= m;
    const bool t = qAbs(p.y() - r.top()) <= m;
    const bool b = qAbs(p.y() - r.bottom()) <= m;
    if (t && l) return TopLeft;
    if (t && rt) return TopRight;
    if (b && l) return BottomLeft;
    if (b && rt) return BottomRight;
    if (l) return Left;
    if (rt) return Right;
    if (t) return Top;
    if (b) return Bottom;
    return r.contains(p) ? Inside : None;
}

void SelectionModel::beginNew(QPoint p)
{
    m_state = State::Dragging;
    m_selection = QRect(p, QSize(1, 1));
    m_selectedWindow = -1;
}

void SelectionModel::press(QPoint p)
{
    m_pressPos = p;
    m_beforePress = m_state;
    m_handle = handleAt(p);
    if (m_handle == Inside) {
        m_state = State::Moving;
        m_origin = m_selection;
    } else if (m_handle != None) {
        m_state = State::Resizing;
        m_origin = m_selection;
    } else {
        beginNew(p);
    }
    emit changed();
}

void SelectionModel::move(QPoint p)
{
    switch (m_state) {
    case State::Idle: {
        int idx = -1;
        const QRect h = snapTarget(p, &idx);
        if (h != m_hover) {
            m_hover = h;
            emit changed();
        }
        return;
    }
    case State::Dragging:
        if ((p - m_pressPos).manhattanLength() >= ClickThreshold)
            m_selection = clamp(fromPoints(m_pressPos, p));
        break;
    case State::Moving: {
        QRect r = m_origin.translated(p - m_pressPos);
        // Keep the whole box inside the desktop bounds while moving.
        QRect bounds;
        for (const QRect& s : m_screens)
            bounds = bounds.united(s);
        if (!bounds.isNull()) {
            if (r.left() < bounds.left()) r.moveLeft(bounds.left());
            if (r.top() < bounds.top()) r.moveTop(bounds.top());
            if (r.right() > bounds.right()) r.moveRight(bounds.right());
            if (r.bottom() > bounds.bottom()) r.moveBottom(bounds.bottom());
        }
        m_selection = r;
        m_selectedWindow = -1;
        break;
    }
    case State::Resizing: {
        QRect r = m_origin;
        const QPoint d = p - m_pressPos;
        if (m_handle == Left || m_handle == TopLeft || m_handle == BottomLeft) r.setLeft(r.left() + d.x());
        if (m_handle == Right || m_handle == TopRight || m_handle == BottomRight) r.setRight(r.right() + d.x());
        if (m_handle == Top || m_handle == TopLeft || m_handle == TopRight) r.setTop(r.top() + d.y());
        if (m_handle == Bottom || m_handle == BottomLeft || m_handle == BottomRight) r.setBottom(r.bottom() + d.y());
        m_selection = clamp(r.normalized());
        m_selectedWindow = -1;
        break;
    }
    case State::Selected:
        return;
    }
    emit changed();
}

void SelectionModel::release(QPoint p)
{
    if (m_state == State::Dragging) {
        if ((p - m_pressPos).manhattanLength() < ClickThreshold) {
            int idx = -1;
            const QRect target = snapTarget(m_pressPos, &idx);
            if (target.isNull()) {
                // Clicked outside every screen: keep the previous state.
                m_state = m_beforePress == State::Selected ? State::Selected : State::Idle;
                m_selection = m_state == State::Selected ? m_selection : QRect();
                emit changed();
                return;
            }
            m_selection = target;
            m_selectedWindow = idx;
        } else {
            m_selection = clamp(fromPoints(m_pressPos, p));
            m_selectedWindow = -1;
        }
        m_state = State::Selected;
    } else if (m_state == State::Moving || m_state == State::Resizing) {
        m_state = State::Selected;
    }
    m_handle = None;
    emit changed();
}
