#include "core/CapturePipeline.h"

#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageWriter>
#include <QPainter>

namespace {
QString extensionFor(const Settings& s) { return s.format == QLatin1String("jpg") ? QStringLiteral("jpg") : QStringLiteral("png"); }
}

CaptureSinks CaptureSinks::real()
{
    CaptureSinks s;
    s.setClipboard = [](const QImage& img) {
        auto* cb = QGuiApplication::clipboard();
        if (!cb)
            return false;
        cb->setImage(img);
        return true;
    };
    s.writeFile = [](const QImage& img, const QString& path, const char* format, int quality) {
        if (!QDir().mkpath(QFileInfo(path).absolutePath()))
            return false;
        QImageWriter w(path, format);
        if (qstrcmp(format, "jpg") == 0)
            w.setQuality(quality);
        // JPG has no alpha: flatten onto white.
        if (qstrcmp(format, "jpg") == 0 && img.hasAlphaChannel()) {
            QImage flat(img.size(), QImage::Format_RGB32);
            flat.fill(Qt::white);
            QPainter p(&flat);
            p.drawImage(0, 0, img);
            p.end();
            return w.write(flat);
        }
        return w.write(img);
    };
    s.exists = [](const QString& p) { return QFileInfo::exists(p); };
    return s;
}

CaptureResult runCapture(const QImage& image, const CaptureInfo& info, const CaptureOptions& opts,
                         const Settings& settings, const CaptureSinks& sinks)
{
    CaptureResult r;
    r.clipboardRequested = opts.toClipboard;
    r.fileRequested = opts.toFile;
    QStringList errors;

    if (image.isNull()) {
        r.error = QStringLiteral("Nothing was captured.");
        return r;
    }
    if (opts.toClipboard) {
        r.clipboardOk = sinks.setClipboard && sinks.setClipboard(image);
        if (!r.clipboardOk)
            errors << QStringLiteral("Couldn't copy to the clipboard.");
    }
    if (opts.toFile) {
        const QString ext = extensionFor(settings);
        r.filePath = buildFilePath(settings.outputDir, opts.detailed ? settings.detailedPattern : settings.pattern,
                                   info, ext, hostRules(), sinks.exists);
        r.fileOk = sinks.writeFile && sinks.writeFile(image, r.filePath, ext == QLatin1String("jpg") ? "jpg" : "png",
                                                      settings.jpgQuality);
        if (!r.fileOk)
            errors << QStringLiteral("Couldn't save to %1: the folder is missing or not writable.")
                          .arg(QDir::toNativeSeparators(settings.outputDir));
    }
    r.error = errors.join(QLatin1Char(' '));
    return r;
}

QString previewPath(const CaptureInfo& info, bool detailed, const Settings& settings)
{
    return QDir::toNativeSeparators(buildFilePath(settings.outputDir,
                                                  detailed ? settings.detailedPattern : settings.pattern, info,
                                                  extensionFor(settings), hostRules(), {}));
}
