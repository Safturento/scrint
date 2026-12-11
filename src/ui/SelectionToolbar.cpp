#include "ui/SelectionToolbar.h"
#include "ui/Icons.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QToolButton>

namespace {
QToolButton* button(QWidget* parent, Icons::Kind icon, const QString& tip, bool checkable)
{
    auto* b = new QToolButton(parent);
    b->setIcon(Icons::make(icon));
    b->setIconSize(QSize(20, 20));
    b->setToolTip(tip);
    b->setCheckable(checkable);
    b->setFocusPolicy(Qt::NoFocus);
    b->setAutoRaise(true);
    b->setCursor(Qt::ArrowCursor);
    return b;
}
}

SelectionToolbar::SelectionToolbar(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, false);
    setCursor(Qt::ArrowCursor);
    setStyleSheet(QStringLiteral(
        "QToolButton { border: 1px solid transparent; border-radius: 4px; padding: 3px; }"
        "QToolButton:hover { background: rgba(255,255,255,0.12); }"
        "QToolButton:checked { background: rgba(80,160,255,0.45); border-color: rgba(120,180,255,0.9); }"
        "QToolButton:disabled { background: transparent; }"
        "QLabel { color: #e8e8e8; padding: 0 6px; }"));

    m_clipboard = button(this, Icons::Clipboard, tr("Copy to clipboard"), true);
    m_file = button(this, Icons::Save, tr("Save to file"), true);
    m_detailed = button(this, Icons::Folder, tr("Save in a folder named after the window title"), true);
    m_path = new QLabel(this);
    m_path->setMinimumWidth(120);
    m_path->setMaximumWidth(420);
    m_gear = button(this, Icons::Gear, tr("Defaults for this app"), false);
    m_menu = new QMenu(m_gear);
    m_gear->setMenu(m_menu);
    m_gear->setPopupMode(QToolButton::InstantPopup);
    m_gear->setStyleSheet(QStringLiteral("QToolButton::menu-indicator { image: none; width: 0; }"));
    m_confirm = button(this, Icons::Confirm, tr("Capture (Enter)"), false);
    m_cancel = button(this, Icons::Cancel, tr("Cancel (Esc)"), false);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(2);
    layout->addWidget(m_clipboard);
    layout->addWidget(m_file);
    layout->addWidget(m_detailed);
    layout->addWidget(m_path, 1);
    layout->addWidget(m_gear);
    layout->addSpacing(4);
    layout->addWidget(m_confirm);
    layout->addWidget(m_cancel);

    for (QToolButton* b : {m_clipboard, m_file, m_detailed}) {
        connect(b, &QToolButton::toggled, this, [this] {
            updateEnabled();
            emit togglesChanged();
        });
    }
    connect(m_confirm, &QToolButton::clicked, this, &SelectionToolbar::confirmRequested);
    connect(m_cancel, &QToolButton::clicked, this, &SelectionToolbar::cancelRequested);
}

void SelectionToolbar::setToggles(bool clipboard, bool file, bool detailed)
{
    const QSignalBlocker a(m_clipboard), b(m_file), c(m_detailed);
    m_clipboard->setChecked(clipboard);
    m_file->setChecked(file);
    m_detailed->setChecked(detailed);
    updateEnabled();
}

bool SelectionToolbar::clipboard() const { return m_clipboard->isChecked(); }
bool SelectionToolbar::file() const { return m_file->isChecked(); }
bool SelectionToolbar::detailed() const { return m_detailed->isChecked(); }

void SelectionToolbar::setPathPreview(const QString& path)
{
    m_fullPath = path;
    m_path->setToolTip(path);
    m_path->setText(m_path->fontMetrics().elidedText(path, Qt::ElideMiddle, m_path->maximumWidth() - 12));
    adjustSize();
}

void SelectionToolbar::updateEnabled()
{
    m_detailed->setEnabled(m_file->isChecked());
    m_path->setEnabled(m_file->isChecked());
    m_path->setVisible(m_file->isChecked());
    m_confirm->setEnabled(m_clipboard->isChecked() || m_file->isChecked());
    adjustSize();
}

void SelectionToolbar::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(255, 255, 255, 40), 1));
    p.setBrush(QColor(32, 32, 36, 235));
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
}
