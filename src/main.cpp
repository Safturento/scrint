#include "App.h"
#include "core/AppName.h"
#include "platform/Platform.h"

#include <QApplication>
#include <QTextStream>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Scrint"));
    QApplication::setOrganizationName(QStringLiteral("Scrint"));
    QApplication::setApplicationVersion(QStringLiteral(SCRINT_VERSION));
    QApplication::setQuitOnLastWindowClosed(false);

    // Debug aid: print what Scrint sees for each window, then exit.
    if (app.arguments().contains(QStringLiteral("--list-windows"))) {
        QTextStream out(stdout);
        for (const WindowInfo& w : visibleWindows()) {
            out << simpleAppName(w.app, {}) << " | " << w.app.processName << " | " << w.app.displayName << " | "
                << w.title << " | " << w.logicalBounds.x() << ',' << w.logicalBounds.y() << ' '
                << w.logicalBounds.width() << 'x' << w.logicalBounds.height() << '\n';
        }
        return 0;
    }

    App scrint;
    if (!scrint.claimSingleInstance())
        return 0;
    scrint.start();
    if (app.arguments().contains(QStringLiteral("--settings")))
        scrint.openSettings();
    return app.exec();
}
