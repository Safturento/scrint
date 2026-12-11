#pragma once
#include "core/Settings.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QKeySequenceEdit;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(const Settings& settings, QWidget* parent = nullptr);
    Settings result() const;
    void setRule(const AppRule& rule); // update or add one row in the Per-app tab

signals:
    void testSound(bool success, const Settings& settings);

private:
    void load(const Settings& s);
    void updatePreviews();
    QWidget* outputPage();
    QWidget* capturePage();
    QWidget* notifyPage();
    QWidget* namesPage();
    QWidget* rulesPage();
    void addRuleRow(const AppRule& rule);

    QLineEdit* m_dir;
    QLineEdit* m_pattern;
    QLineEdit* m_detailedPattern;
    QLabel* m_preview;
    QLabel* m_detailedPreview;
    QComboBox* m_format;
    QSpinBox* m_quality;
    QKeySequenceEdit* m_selectionKey;
    QKeySequenceEdit* m_windowKey;
    QCheckBox* m_clipboardDefault;
    QCheckBox* m_fileDefault;
    QCheckBox* m_detailedDefault;
    QCheckBox* m_notifySuccess;
    QCheckBox* m_notifyFailure;
    QCheckBox* m_soundSuccess;
    QCheckBox* m_soundFailure;
    QLineEdit* m_successSound;
    QLineEdit* m_failureSound;
    QTableWidget* m_aliases;
    QTableWidget* m_rules;
    QCheckBox* m_startWithOs;
    QCheckBox* m_checkForUpdates;
};
