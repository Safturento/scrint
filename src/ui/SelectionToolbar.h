#pragma once
#include <QWidget>

class QLabel;
class QMenu;
class QToolButton;

// Icon bar shown beside a finished selection.
class SelectionToolbar : public QWidget {
    Q_OBJECT
public:
    explicit SelectionToolbar(QWidget* parent = nullptr);

    void setToggles(bool clipboard, bool file, bool detailed);
    bool clipboard() const;
    bool file() const;
    bool detailed() const;
    void setPathPreview(const QString& path);
    QMenu* ruleMenu() const { return m_menu; } // filled by the session on aboutToShow

signals:
    void togglesChanged();
    void confirmRequested();
    void cancelRequested();

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void updateEnabled();
    QToolButton* m_clipboard;
    QToolButton* m_file;
    QToolButton* m_detailed;
    QToolButton* m_confirm;
    QToolButton* m_cancel;
    QLabel* m_path;
    QToolButton* m_gear;
    QMenu* m_menu;
    QString m_fullPath;
};
