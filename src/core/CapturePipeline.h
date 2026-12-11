#pragma once
#include "core/PathBuilder.h"
#include "core/Settings.h"

#include <QImage>
#include <functional>

struct CaptureOptions {
    bool toClipboard = true;
    bool toFile = true;
    bool detailed = false;
};

struct CaptureResult {
    bool clipboardRequested = false;
    bool fileRequested = false;
    bool clipboardOk = false;
    bool fileOk = false;
    QString filePath;
    QString error;
    bool ok() const { return (!clipboardRequested || clipboardOk) && (!fileRequested || fileOk); }
};

struct CaptureSinks {
    std::function<bool(const QImage&)> setClipboard;
    // Creates parent folders, then writes the image.
    std::function<bool(const QImage&, const QString& path, const char* format, int quality)> writeFile;
    std::function<bool(const QString&)> exists;
    static CaptureSinks real(); // needs a QGuiApplication for the clipboard
};

// Clipboard first, then file; a failed save never undoes the clipboard copy.
CaptureResult runCapture(const QImage& image, const CaptureInfo& info, const CaptureOptions& opts,
                         const Settings& settings, const CaptureSinks& sinks);

// The path a capture would be saved to right now (ignores files that already exist).
QString previewPath(const CaptureInfo& info, bool detailed, const Settings& settings);
