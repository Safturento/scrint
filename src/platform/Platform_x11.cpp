#include "platform/PlatformCommon.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <unistd.h>

namespace {

// Windows can vanish between listing and querying them. Xlib's default handler would
// exit the process on BadWindow, so errors on our connection are ignored instead.
int ignoreXErrors(Display*, XErrorEvent*) { return 0; }

Display* display()
{
    // Our own connection, so we don't depend on Qt's private native interfaces.
    static Display* d = [] {
        if (QGuiApplication::platformName() != QLatin1String("xcb"))
            return static_cast<Display*>(nullptr);
        XSetErrorHandler(ignoreXErrors);
        return XOpenDisplay(nullptr);
    }();
    return d;
}

bool exists(Window w)
{
    XWindowAttributes attrs;
    return XGetWindowAttributes(display(), w, &attrs) != 0;
}

Atom atom(const char* name) { return XInternAtom(display(), name, False); }

QByteArray property(Window w, Atom prop, Atom type, int format, unsigned long* count)
{
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long n = 0, after = 0;
    unsigned char* data = nullptr;
    *count = 0;
    if (XGetWindowProperty(display(), w, prop, 0, 1 << 20, False, type, &actualType, &actualFormat, &n, &after, &data)
            != Success || !data)
        return {};
    QByteArray out;
    if (actualFormat == format) {
        const int unit = format == 32 ? int(sizeof(long)) : format / 8; // Xlib returns 32-bit items as long
        out = QByteArray(reinterpret_cast<const char*>(data), int(n) * unit);
        *count = n;
    }
    XFree(data);
    return out;
}

QList<Window> windowList(const char* name)
{
    unsigned long n = 0;
    const QByteArray raw = property(DefaultRootWindow(display()), atom(name), XA_WINDOW, 32, &n);
    QList<Window> out;
    const auto* items = reinterpret_cast<const long*>(raw.constData());
    for (unsigned long i = 0; i < n; ++i)
        out << Window(items[i]);
    return out;
}

long cardinal(Window w, const char* name, long fallback)
{
    unsigned long n = 0;
    const QByteArray raw = property(w, atom(name), XA_CARDINAL, 32, &n);
    return n ? reinterpret_cast<const long*>(raw.constData())[0] : fallback;
}

QString title(Window w)
{
    unsigned long n = 0;
    QByteArray raw = property(w, atom("_NET_WM_NAME"), atom("UTF8_STRING"), 8, &n);
    if (n)
        return QString::fromUtf8(raw);
    raw = property(w, XA_WM_NAME, XA_STRING, 8, &n);
    return QString::fromLatin1(raw);
}

bool isHidden(Window w)
{
    unsigned long n = 0;
    const QByteArray raw = property(w, atom("_NET_WM_STATE"), XA_ATOM, 32, &n);
    const auto* items = reinterpret_cast<const long*>(raw.constData());
    const Atom hidden = atom("_NET_WM_STATE_HIDDEN");
    for (unsigned long i = 0; i < n; ++i) {
        if (Atom(items[i]) == hidden)
            return true;
    }
    XWindowAttributes attrs;
    return !XGetWindowAttributes(display(), w, &attrs) || attrs.map_state != IsViewable;
}

QRect nativeFrame(Window w)
{
    Window root = 0, child = 0;
    int x = 0, y = 0;
    unsigned int width = 0, height = 0, border = 0, depth = 0;
    if (!XGetGeometry(display(), w, &root, &x, &y, &width, &height, &border, &depth))
        return {};
    int rx = 0, ry = 0;
    XTranslateCoordinates(display(), w, root, 0, 0, &rx, &ry, &child);
    QRect r(rx, ry, int(width), int(height));
    unsigned long n = 0;
    const QByteArray ext = property(w, atom("_NET_FRAME_EXTENTS"), XA_CARDINAL, 32, &n);
    if (n == 4) {
        const auto* e = reinterpret_cast<const long*>(ext.constData()); // left, right, top, bottom
        r.adjust(-int(e[0]), -int(e[2]), int(e[1]), int(e[3]));
    }
    return r;
}

WindowInfo describe(Window w)
{
    WindowInfo info;
    info.logicalBounds = nativeRectToLogical(nativeFrame(w));
    info.title = title(w);
    XClassHint hint{};
    if (XGetClassHint(display(), w, &hint)) {
        info.app.displayName = QString::fromLocal8Bit(hint.res_class);
        if (hint.res_name)
            XFree(hint.res_name);
        if (hint.res_class)
            XFree(hint.res_class);
    }
    const long pid = cardinal(w, "_NET_WM_PID", 0);
    if (pid > 0) {
        QFile comm(QStringLiteral("/proc/%1/comm").arg(pid));
        if (comm.open(QIODevice::ReadOnly))
            info.app.processName = QString::fromLocal8Bit(comm.readAll()).trimmed();
    }
    info.app.windowTitle = info.title;
    return info;
}

} // namespace

QList<WindowInfo> visibleWindows()
{
    if (!display())
        return {};
    QList<Window> stack = windowList("_NET_CLIENT_LIST_STACKING"); // bottom to top
    const long self = long(getpid());
    QList<WindowInfo> out;
    for (auto it = stack.crbegin(); it != stack.crend(); ++it) {
        if (cardinal(*it, "_NET_WM_PID", 0) == self || isHidden(*it))
            continue;
        WindowInfo w = describe(*it);
        if (w.logicalBounds.width() > 1 && w.logicalBounds.height() > 1)
            out << w;
    }
    return out;
}

std::optional<WindowInfo> focusedWindow()
{
    if (!display())
        return std::nullopt;
    Window target = 0;
    const QList<Window> active = windowList("_NET_ACTIVE_WINDOW");
    if (!active.isEmpty() && active.first() && exists(active.first()))
        target = active.first();
    if (!target) {
        // No usable _NET_ACTIVE_WINDOW: walk up from the input focus to a managed window.
        const QList<Window> clients = windowList("_NET_CLIENT_LIST");
        Window w = 0;
        int revert = 0;
        XGetInputFocus(display(), &w, &revert);
        while (w && w != PointerRoot && !clients.contains(w)) {
            Window root = 0, parent = 0, *children = nullptr;
            unsigned int n = 0;
            if (!XQueryTree(display(), w, &root, &parent, &children, &n))
                break;
            if (children)
                XFree(children);
            w = parent == root ? 0 : parent;
        }
        target = w;
    }
    if (!target || target == PointerRoot || cardinal(target, "_NET_WM_PID", 0) == long(getpid()))
        return std::nullopt;
    return describe(target);
}

bool setStartWithOs(bool enable)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart");
    const QString path = dir + QStringLiteral("/scrint.desktop");
    if (!enable)
        return !QFile::exists(path) || QFile::remove(path);
    QDir().mkpath(dir);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Scrint\nExec=\"%1\"\nX-GNOME-Autostart-enabled=true\n")
                .arg(QCoreApplication::applicationFilePath())
                .toUtf8());
    return true;
}

bool startWithOsEnabled()
{
    return QFile::exists(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                         + QStringLiteral("/autostart/scrint.desktop"));
}
