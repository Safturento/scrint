#pragma once
#include <QIcon>

// Small monochrome icons drawn in code, so no image plugins are needed at runtime.
namespace Icons {
enum Kind { Clipboard, Save, Folder, Confirm, Cancel, App, Gear };
QIcon make(Kind kind, const QColor& color = QColor(235, 235, 235));
}
