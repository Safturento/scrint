// Fallback for platforms without window information (e.g. Wayland without X11).
#include "platform/Platform.h"

QList<WindowInfo> visibleWindows() { return {}; }
std::optional<WindowInfo> focusedWindow() { return std::nullopt; }
bool setStartWithOs(bool) { return false; }
bool startWithOsEnabled() { return false; }
