#include "platform/PlatformCommon.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSettings>

#include <iterator>
#include <string>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>

namespace {

QString windowTitle(HWND h)
{
    const int len = GetWindowTextLengthW(h);
    if (len <= 0)
        return {};
    std::wstring buf(size_t(len) + 1, L'\0');
    const int n = GetWindowTextW(h, buf.data(), len + 1);
    return QString::fromWCharArray(buf.data(), n);
}

QString className(HWND h)
{
    wchar_t buf[256];
    const int n = GetClassNameW(h, buf, 256);
    return QString::fromWCharArray(buf, n);
}

QString exePath(DWORD pid)
{
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc)
        return {};
    wchar_t buf[MAX_PATH * 2];
    DWORD size = DWORD(std::size(buf));
    QString path;
    if (QueryFullProcessImageNameW(proc, 0, buf, &size))
        path = QString::fromWCharArray(buf, int(size));
    CloseHandle(proc);
    return path;
}

QString versionString(const QString& exe, const wchar_t* field)
{
    const std::wstring path = exe.toStdWString();
    DWORD dummy = 0;
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &dummy);
    if (!size)
        return {};
    QByteArray data(int(size), Qt::Uninitialized);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data()))
        return {};
    struct LangCp { WORD lang; WORD cp; };
    LangCp* trans = nullptr;
    UINT transLen = 0;
    QList<QString> keys;
    if (VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&trans), &transLen)) {
        for (UINT i = 0; i < transLen / sizeof(LangCp); ++i)
            keys << QString::asprintf("\\StringFileInfo\\%04x%04x\\", trans[i].lang, trans[i].cp);
    }
    keys << QStringLiteral("\\StringFileInfo\\040904b0\\") << QStringLiteral("\\StringFileInfo\\040904e4\\");
    for (const QString& k : keys) {
        const std::wstring q = (k + QString::fromWCharArray(field)).toStdWString();
        wchar_t* value = nullptr;
        UINT len = 0;
        if (VerQueryValueW(data.data(), q.c_str(), reinterpret_cast<void**>(&value), &len) && len > 1)
            return QString::fromWCharArray(value).trimmed();
    }
    return {};
}

QString displayNameFor(const QString& exe)
{
    static QHash<QString, QString> cache;
    const auto it = cache.constFind(exe);
    if (it != cache.cend())
        return *it;
    QString name = versionString(exe, L"FileDescription");
    if (name.isEmpty())
        name = versionString(exe, L"ProductName");
    cache.insert(exe, name);
    return name;
}

// UWP apps are hosted by ApplicationFrameHost; the real process owns a child CoreWindow.
DWORD realPid(HWND h, DWORD pid, const QString& exe)
{
    if (QFileInfo(exe).baseName().compare(QLatin1String("ApplicationFrameHost"), Qt::CaseInsensitive) != 0)
        return pid;
    struct Ctx { DWORD host; DWORD found; } ctx{pid, 0};
    EnumChildWindows(h, [](HWND child, LPARAM lp) -> BOOL {
        auto* c = reinterpret_cast<Ctx*>(lp);
        DWORD p = 0;
        GetWindowThreadProcessId(child, &p);
        if (p && p != c->host) {
            c->found = p;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found ? ctx.found : pid;
}

QRect nativeBounds(HWND h)
{
    RECT r{};
    if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r))))
        GetWindowRect(h, &r);
    return QRect(QPoint(r.left, r.top), QPoint(r.right - 1, r.bottom - 1));
}

bool isCloaked(HWND h)
{
    DWORD cloaked = 0;
    return SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked;
}

std::optional<WindowInfo> describe(HWND h)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    WindowInfo w;
    w.logicalBounds = nativeRectToLogical(nativeBounds(h));
    w.title = windowTitle(h);
    QString exe = exePath(pid);
    const DWORD real = realPid(h, pid, exe);
    if (real != pid)
        exe = exePath(real);
    w.app.processName = QFileInfo(exe).completeBaseName();
    w.app.displayName = exe.isEmpty() ? QString() : displayNameFor(exe);
    w.app.windowTitle = w.title;
    return w;
}

bool isCandidate(HWND h)
{
    if (!IsWindowVisible(h) || IsIconic(h) || isCloaked(h))
        return false;
    const LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if ((ex & WS_EX_TOOLWINDOW) && !(ex & WS_EX_APPWINDOW))
        return false;
    if (ex & WS_EX_TRANSPARENT)
        return false; // click-through overlays (GPU, recording, game overlays)
    if (ex & WS_EX_LAYERED) {
        BYTE alpha = 255;
        DWORD flags = 0;
        if (GetLayeredWindowAttributes(h, nullptr, &alpha, &flags) && (flags & LWA_ALPHA) && alpha == 0)
            return false;
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId())
        return false;
    const QString cls = className(h);
    if (cls == QLatin1String("Progman") || cls == QLatin1String("WorkerW"))
        return false; // the desktop: a click there should select the monitor
    const QRect b = nativeBounds(h);
    return b.width() > 1 && b.height() > 1;
}

} // namespace

QList<WindowInfo> visibleWindows()
{
    QList<HWND> handles;
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        if (isCandidate(h))
            reinterpret_cast<QList<HWND>*>(lp)->append(h);
        return TRUE;
    }, reinterpret_cast<LPARAM>(&handles)); // EnumWindows walks the z-order top to bottom
    QList<WindowInfo> out;
    for (HWND h : handles) {
        if (auto w = describe(h))
            out << *w;
    }
    return out;
}

std::optional<WindowInfo> focusedWindow()
{
    HWND h = GetForegroundWindow();
    if (!h)
        return std::nullopt;
    h = GetAncestor(h, GA_ROOT);
    if (!h || IsIconic(h) || className(h) == QLatin1String("Progman") || className(h) == QLatin1String("WorkerW"))
        return std::nullopt;
    return describe(h);
}

bool setStartWithOs(bool enable)
{
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                  QSettings::NativeFormat);
    if (enable)
        run.setValue(QStringLiteral("Scrint"),
                     QLatin1Char('"') + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + QLatin1Char('"'));
    else
        run.remove(QStringLiteral("Scrint"));
    run.sync();
    return run.status() == QSettings::NoError;
}

bool startWithOsEnabled()
{
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                  QSettings::NativeFormat);
    return run.contains(QStringLiteral("Scrint"));
}
