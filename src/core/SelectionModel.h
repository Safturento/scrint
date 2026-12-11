#pragma once
#include <QList>
#include <QObject>
#include <QRect>

struct WindowRect {
    QRect rect; // logical coordinates
    int index;  // index into the caller's window list
};

// Selection-mode state machine, in logical virtual-desktop coordinates. No widgets.
class SelectionModel : public QObject {
    Q_OBJECT
public:
    enum class State { Idle, Dragging, Selected, Moving, Resizing };
    enum Handle { None, Inside, Left, Right, Top, Bottom, TopLeft, TopRight, BottomLeft, BottomRight };

    static constexpr int ClickThreshold = 4; // px of movement below which press+release is a click
    static constexpr int HandleMargin = 8;   // px around edges that grab a resize handle

    explicit SelectionModel(QObject* parent = nullptr) : QObject(parent) {}

    void setWindows(QList<WindowRect> topmostFirst) { m_windows = std::move(topmostFirst); }
    void setScreens(QList<QRect> logicalScreens) { m_screens = std::move(logicalScreens); }

    void press(QPoint p);
    void move(QPoint p);
    void release(QPoint p);

    QRect selection() const { return m_selection; }
    State state() const { return m_state; }
    bool hasSelection() const { return m_state == State::Selected || m_state == State::Moving || m_state == State::Resizing; }
    int selectedWindow() const { return m_selectedWindow; } // -1 for a free rectangle
    QRect hoverRect() const { return m_hover; }             // what a click would select
    Handle handleAt(QPoint p) const;

    // Topmost window containing p, or -1.
    int windowAt(QPoint p) const;

signals:
    void changed();

private:
    QRect clamp(QRect r) const;
    QRect snapTarget(QPoint p, int* windowIndex) const;
    void beginNew(QPoint p);

    QList<WindowRect> m_windows;
    QList<QRect> m_screens;
    State m_state = State::Idle;
    State m_beforePress = State::Idle;
    QRect m_selection;
    QRect m_hover;
    QRect m_origin; // selection at the start of a move/resize
    QPoint m_pressPos;
    Handle m_handle = None;
    int m_selectedWindow = -1;
};
