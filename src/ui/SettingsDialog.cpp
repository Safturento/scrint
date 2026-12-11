#include "ui/SettingsDialog.h"

#include "core/CapturePipeline.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
// QKeySequenceEdit records up to four chords; a global hotkey uses only the first.
QKeySequence firstChord(const QKeySequence& k) { return k.isEmpty() ? QKeySequence() : QKeySequence(k[0]); }

QWidget* withBrowse(QLineEdit* edit, const std::function<void()>& browse)
{
    auto* w = new QWidget;
    auto* l = new QHBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->addWidget(edit, 1);
    auto* b = new QPushButton(QObject::tr("Browse…"));
    QObject::connect(b, &QPushButton::clicked, browse);
    l->addWidget(b);
    return w;
}
}

SettingsDialog::SettingsDialog(const Settings& settings, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Scrint Settings"));
    auto* tabs = new QTabWidget;
    tabs->addTab(outputPage(), tr("Output"));
    tabs->addTab(capturePage(), tr("Capture"));
    tabs->addTab(notifyPage(), tr("Notifications"));
    tabs->addTab(rulesPage(), tr("Per-app defaults"));
    tabs->addTab(namesPage(), tr("App names"));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this,
            [this] { load(Settings::defaults()); });

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(tabs);
    layout->addWidget(buttons);

    load(settings);
    resize(620, sizeHint().height());
}

QWidget* SettingsDialog::outputPage()
{
    auto* page = new QWidget;
    auto* form = new QFormLayout(page);

    m_dir = new QLineEdit;
    form->addRow(tr("Folder:"), withBrowse(m_dir, [this] {
        const QString d = QFileDialog::getExistingDirectory(this, tr("Screenshot folder"), m_dir->text());
        if (!d.isEmpty())
            m_dir->setText(QDir::toNativeSeparators(d));
    }));

    m_pattern = new QLineEdit;
    m_preview = new QLabel;
    m_detailedPattern = new QLineEdit;
    m_detailedPreview = new QLabel;
    for (QLabel* l : {m_preview, m_detailedPreview}) {
        l->setTextInteractionFlags(Qt::TextSelectableByMouse);
        l->setWordWrap(true);
        QFont f = l->font();
        f.setItalic(true);
        l->setFont(f);
    }
    form->addRow(tr("File name pattern:"), m_pattern);
    form->addRow(QString(), m_preview);
    form->addRow(tr("Detailed pattern:"), m_detailedPattern);
    form->addRow(QString(), m_detailedPreview);
    auto* help = new QLabel(tr("Variables: <b>${app}</b> simple app name, <b>${title}</b> full window title, "
                               "<b>${shorttitle}</b> window title without the app name, "
                               "<b>${capturetime:yyyy-MM-dd HH_mm_ss}</b> capture time. Use / or \\ for folders."));
    help->setWordWrap(true);
    form->addRow(QString(), help);

    m_format = new QComboBox;
    m_format->addItem(QStringLiteral("PNG"), QStringLiteral("png"));
    m_format->addItem(QStringLiteral("JPG"), QStringLiteral("jpg"));
    m_quality = new QSpinBox;
    m_quality->setRange(1, 100);
    auto* fmtRow = new QWidget;
    auto* fl = new QHBoxLayout(fmtRow);
    fl->setContentsMargins(0, 0, 0, 0);
    fl->addWidget(m_format);
    fl->addWidget(new QLabel(tr("JPG quality:")));
    fl->addWidget(m_quality);
    fl->addStretch();
    form->addRow(tr("Format:"), fmtRow);

    m_startWithOs = new QCheckBox(tr("Start Scrint when I sign in"));
    form->addRow(QString(), m_startWithOs);
    m_checkForUpdates = new QCheckBox(tr("Check for updates automatically"));
    form->addRow(QString(), m_checkForUpdates);

    for (QLineEdit* e : {m_dir, m_pattern, m_detailedPattern})
        connect(e, &QLineEdit::textChanged, this, &SettingsDialog::updatePreviews);
    connect(m_format, &QComboBox::currentIndexChanged, this, [this] {
        m_quality->setEnabled(m_format->currentData().toString() == QLatin1String("jpg"));
        updatePreviews();
    });
    return page;
}

QWidget* SettingsDialog::capturePage()
{
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);

    auto* keys = new QGroupBox(tr("Hotkeys"));
    auto* kf = new QFormLayout(keys);
    m_selectionKey = new QKeySequenceEdit;
    m_windowKey = new QKeySequenceEdit;
    const auto keyRow = [](QKeySequenceEdit* edit) {
        auto* row = new QWidget;
        auto* l = new QHBoxLayout(row);
        l->setContentsMargins(0, 0, 0, 0);
        l->addWidget(edit, 1);
        auto* clear = new QPushButton(QObject::tr("Clear"));
        clear->setToolTip(QObject::tr("Turn this hotkey off"));
        QObject::connect(clear, &QPushButton::clicked, edit, &QKeySequenceEdit::clear);
        l->addWidget(clear);
        return row;
    };
    kf->addRow(tr("Select a region or window:"), keyRow(m_selectionKey));
    kf->addRow(tr("Capture the focused window:"), keyRow(m_windowKey));
    auto* keyHelp = new QLabel(tr("Click a box and press the new keys. Clear a hotkey to turn it off; "
                                  "both captures stay available from the tray menu."));
    keyHelp->setWordWrap(true);
    kf->addRow(keyHelp);
    v->addWidget(keys);

    auto* defs = new QGroupBox(tr("When a selection opens"));
    auto* dl = new QVBoxLayout(defs);
    m_clipboardDefault = new QCheckBox(tr("Copy to clipboard"));
    m_fileDefault = new QCheckBox(tr("Save to file"));
    m_detailedDefault = new QCheckBox(tr("Use the detailed pattern"));
    dl->addWidget(m_clipboardDefault);
    dl->addWidget(m_fileDefault);
    dl->addWidget(m_detailedDefault);
    auto* note = new QLabel(tr("The window hotkey always uses these settings too, without showing anything."));
    note->setWordWrap(true);
    dl->addWidget(note);
    v->addWidget(defs);
    v->addStretch();
    return page;
}

QWidget* SettingsDialog::notifyPage()
{
    auto* page = new QWidget;
    auto* form = new QFormLayout(page);
    m_notifySuccess = new QCheckBox(tr("Show a notification when a capture succeeds"));
    m_notifyFailure = new QCheckBox(tr("Show a notification when a capture fails"));
    m_soundSuccess = new QCheckBox(tr("Play a sound when a capture succeeds"));
    m_soundFailure = new QCheckBox(tr("Play a sound when a capture fails"));
    form->addRow(m_notifySuccess);
    form->addRow(m_notifyFailure);
    form->addRow(m_soundSuccess);
    form->addRow(m_soundFailure);

    auto soundRow = [this, form](const QString& label, QLineEdit*& edit, bool success) {
        edit = new QLineEdit;
        edit->setPlaceholderText(tr("Built-in sound"));
        auto* row = withBrowse(edit, [this, edit] {
            const QString f = QFileDialog::getOpenFileName(this, tr("Choose a sound"), edit->text(), tr("WAV files (*.wav)"));
            if (!f.isEmpty())
                edit->setText(QDir::toNativeSeparators(f));
        });
        auto* test = new QPushButton(tr("Test"));
        row->layout()->addWidget(test);
        connect(test, &QPushButton::clicked, this, [this, success] { emit testSound(success, result()); });
        form->addRow(label, row);
    };
    soundRow(tr("Success sound:"), m_successSound, true);
    soundRow(tr("Failure sound:"), m_failureSound, false);
    return page;
}

QWidget* SettingsDialog::namesPage()
{
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    auto* help = new QLabel(tr("Rename apps for ${app}. Match on the program name (e.g. <i>code</i> or "
                               "<i>code.exe</i>) or the name Scrint detects (e.g. <i>Visual Studio Code</i>)."));
    help->setWordWrap(true);
    v->addWidget(help);
    m_aliases = new QTableWidget(0, 2);
    m_aliases->setHorizontalHeaderLabels({tr("Detected name"), tr("Use this name")});
    m_aliases->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_aliases->verticalHeader()->hide();
    v->addWidget(m_aliases, 1);
    auto* row = new QHBoxLayout;
    auto* add = new QPushButton(tr("Add"));
    auto* remove = new QPushButton(tr("Remove"));
    row->addWidget(add);
    row->addWidget(remove);
    row->addStretch();
    v->addLayout(row);
    connect(add, &QPushButton::clicked, this, [this] {
        const int r = m_aliases->rowCount();
        m_aliases->insertRow(r);
        m_aliases->setItem(r, 0, new QTableWidgetItem);
        m_aliases->setItem(r, 1, new QTableWidgetItem);
        m_aliases->editItem(m_aliases->item(r, 0));
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (m_aliases->currentRow() >= 0)
            m_aliases->removeRow(m_aliases->currentRow());
    });
    return page;
}

namespace {
enum RuleColumn { ColApp, ColClipboard, ColFile, ColDetailed, ColFolder, ColPattern, ColCount };

QComboBox* triCombo(std::optional<bool> v)
{
    auto* c = new QComboBox;
    c->addItem(QObject::tr("Default"));
    c->addItem(QObject::tr("On"));
    c->addItem(QObject::tr("Off"));
    c->setCurrentIndex(!v ? 0 : (*v ? 1 : 2));
    return c;
}

std::optional<bool> triValue(QWidget* w)
{
    const int i = static_cast<QComboBox*>(w)->currentIndex();
    if (i == 1)
        return true;
    if (i == 2)
        return false;
    return std::nullopt;
}
}

QWidget* SettingsDialog::rulesPage()
{
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    auto* help = new QLabel(tr("Override the defaults for specific apps, by the name ${app} gives them "
                               "(e.g. <i>Firefox</i>). Leave a cell on Default or empty to use the global setting. "
                               "You can also set these from the gear button while selecting."));
    help->setWordWrap(true);
    v->addWidget(help);
    m_rules = new QTableWidget(0, ColCount);
    m_rules->setHorizontalHeaderLabels({tr("App"), tr("Clipboard"), tr("File"), tr("Detailed"), tr("Folder"), tr("Pattern")});
    m_rules->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_rules->horizontalHeader()->setSectionResizeMode(ColFolder, QHeaderView::Stretch);
    m_rules->horizontalHeader()->setSectionResizeMode(ColPattern, QHeaderView::Stretch);
    m_rules->verticalHeader()->hide();
    v->addWidget(m_rules, 1);
    auto* row = new QHBoxLayout;
    auto* add = new QPushButton(tr("Add"));
    auto* folder = new QPushButton(tr("Choose folder…"));
    auto* remove = new QPushButton(tr("Remove"));
    row->addWidget(add);
    row->addWidget(folder);
    row->addWidget(remove);
    row->addStretch();
    v->addLayout(row);
    connect(add, &QPushButton::clicked, this, [this] {
        addRuleRow(AppRule{});
        m_rules->editItem(m_rules->item(m_rules->rowCount() - 1, ColApp));
    });
    connect(folder, &QPushButton::clicked, this, [this] {
        const int r = m_rules->currentRow();
        if (r < 0)
            return;
        const QString d = QFileDialog::getExistingDirectory(this, tr("Folder"), m_rules->item(r, ColFolder)->text());
        if (!d.isEmpty())
            m_rules->item(r, ColFolder)->setText(QDir::toNativeSeparators(d));
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (m_rules->currentRow() >= 0)
            m_rules->removeRow(m_rules->currentRow());
    });
    return page;
}

void SettingsDialog::addRuleRow(const AppRule& rule)
{
    const int r = m_rules->rowCount();
    m_rules->insertRow(r);
    m_rules->setItem(r, ColApp, new QTableWidgetItem(rule.app));
    m_rules->setCellWidget(r, ColClipboard, triCombo(rule.clipboard));
    m_rules->setCellWidget(r, ColFile, triCombo(rule.file));
    m_rules->setCellWidget(r, ColDetailed, triCombo(rule.detailed));
    auto* folder = new QTableWidgetItem(QDir::toNativeSeparators(rule.outputDir));
    folder->setToolTip(tr("Empty = the global folder"));
    m_rules->setItem(r, ColFolder, folder);
    auto* pattern = new QTableWidgetItem(rule.pattern);
    pattern->setToolTip(tr("Empty = the global pattern"));
    m_rules->setItem(r, ColPattern, pattern);
}

void SettingsDialog::setRule(const AppRule& rule)
{
    for (int r = 0; r < m_rules->rowCount(); ++r) {
        if (m_rules->item(r, ColApp) && m_rules->item(r, ColApp)->text().compare(rule.app, Qt::CaseInsensitive) == 0) {
            m_rules->removeRow(r);
            break;
        }
    }
    if (!rule.isEmpty())
        addRuleRow(rule);
}

void SettingsDialog::load(const Settings& s)
{
    m_dir->setText(QDir::toNativeSeparators(s.outputDir));
    m_pattern->setText(s.pattern);
    m_detailedPattern->setText(s.detailedPattern);
    m_format->setCurrentIndex(s.format == QLatin1String("jpg") ? 1 : 0);
    m_quality->setValue(s.jpgQuality);
    m_quality->setEnabled(s.format == QLatin1String("jpg"));
    m_selectionKey->setKeySequence(s.selectionHotkey);
    m_windowKey->setKeySequence(s.windowHotkey);
    m_clipboardDefault->setChecked(s.clipboardDefault);
    m_fileDefault->setChecked(s.fileDefault);
    m_detailedDefault->setChecked(s.detailedDefault);
    m_notifySuccess->setChecked(s.notifySuccess);
    m_notifyFailure->setChecked(s.notifyFailure);
    m_soundSuccess->setChecked(s.soundSuccess);
    m_soundFailure->setChecked(s.soundFailure);
    m_successSound->setText(QDir::toNativeSeparators(s.successSoundPath));
    m_failureSound->setText(QDir::toNativeSeparators(s.failureSoundPath));
    m_aliases->setRowCount(0);
    for (auto it = s.aliases.cbegin(); it != s.aliases.cend(); ++it) {
        const int r = m_aliases->rowCount();
        m_aliases->insertRow(r);
        m_aliases->setItem(r, 0, new QTableWidgetItem(it.key()));
        m_aliases->setItem(r, 1, new QTableWidgetItem(it.value()));
    }
    m_startWithOs->setChecked(s.startWithOs);
    m_rules->setRowCount(0);
    for (const AppRule& r : s.appRules)
        addRuleRow(r);
    m_checkForUpdates->setChecked(s.checkForUpdates);
    updatePreviews();
}

Settings SettingsDialog::result() const
{
    Settings s;
    s.outputDir = QDir::fromNativeSeparators(m_dir->text().trimmed());
    s.pattern = m_pattern->text();
    s.detailedPattern = m_detailedPattern->text();
    s.format = m_format->currentData().toString();
    s.jpgQuality = m_quality->value();
    s.selectionHotkey = firstChord(m_selectionKey->keySequence());
    s.windowHotkey = firstChord(m_windowKey->keySequence());
    s.clipboardDefault = m_clipboardDefault->isChecked();
    s.fileDefault = m_fileDefault->isChecked();
    s.detailedDefault = m_detailedDefault->isChecked();
    s.notifySuccess = m_notifySuccess->isChecked();
    s.notifyFailure = m_notifyFailure->isChecked();
    s.soundSuccess = m_soundSuccess->isChecked();
    s.soundFailure = m_soundFailure->isChecked();
    s.successSoundPath = QDir::fromNativeSeparators(m_successSound->text().trimmed());
    s.failureSoundPath = QDir::fromNativeSeparators(m_failureSound->text().trimmed());
    for (int r = 0; r < m_aliases->rowCount(); ++r) {
        const auto* from = m_aliases->item(r, 0);
        const auto* to = m_aliases->item(r, 1);
        if (from && to && !from->text().trimmed().isEmpty() && !to->text().trimmed().isEmpty())
            s.aliases.insert(from->text().trimmed(), to->text().trimmed());
    }
    s.startWithOs = m_startWithOs->isChecked();
    for (int r = 0; r < m_rules->rowCount(); ++r) {
        AppRule rule;
        rule.app = m_rules->item(r, ColApp) ? m_rules->item(r, ColApp)->text().trimmed() : QString();
        rule.clipboard = triValue(m_rules->cellWidget(r, ColClipboard));
        rule.file = triValue(m_rules->cellWidget(r, ColFile));
        rule.detailed = triValue(m_rules->cellWidget(r, ColDetailed));
        rule.outputDir = m_rules->item(r, ColFolder) ? QDir::fromNativeSeparators(m_rules->item(r, ColFolder)->text().trimmed()) : QString();
        rule.pattern = m_rules->item(r, ColPattern) ? m_rules->item(r, ColPattern)->text().trimmed() : QString();
        if (!rule.app.isEmpty())
            s.setRule(rule);
    }
    s.checkForUpdates = m_checkForUpdates->isChecked();
    return s;
}

void SettingsDialog::updatePreviews()
{
    const Settings s = result();
    const CaptureInfo sample{QStringLiteral("Firefox"), QStringLiteral("Example page — Mozilla Firefox"),
                             QDateTime::currentDateTime()};
    m_preview->setText(previewPath(sample, false, s));
    m_detailedPreview->setText(previewPath(sample, true, s));
}
