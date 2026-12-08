#include "download_manager.h"

#include "desktop_integration.h"

#include <QFileInfo>
#include <QStandardPaths>
#include <QWebEngineDownloadRequest>
#include <QWebEngineProfile>

QString uniqueDownloadName(const QString &suggested, const QDir &directory,
                           const QSet<QString> &reserved) {
    QString normalized = suggested;
    normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));
    QString name = QFileInfo(normalized).fileName().trimmed();
    if (name.isEmpty() || name == QStringLiteral(".") || name == QStringLiteral("..")) {
        name = QStringLiteral("download");
    }
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    const QString stem = dot > 0 ? name.left(dot) : name;
    const QString extension = dot > 0 ? name.mid(dot) : QString();
    for (int suffix = 0;; ++suffix) {
        const QString candidate = suffix == 0
                                      ? name
                                      : stem + QStringLiteral(" (%1)").arg(suffix) + extension;
        if (!directory.exists(candidate) &&
            !QFileInfo(directory.filePath(candidate)).isSymbolicLink() &&
            !reserved.contains(candidate)) {
            return candidate;
        }
    }
}

DownloadManager::DownloadManager(QWebEngineProfile *profile, DesktopIntegration *desktop,
                                 QString downloadDirectory, QObject *parent)
    : QObject(parent),
      desktop_(desktop),
      downloadDirectory_(downloadDirectory.isEmpty()
                             ? QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)
                             : std::move(downloadDirectory)) {
    connect(profile, &QWebEngineProfile::downloadRequested, this,
            &DownloadManager::handleDownload);
}

void DownloadManager::handleDownload(QWebEngineDownloadRequest *request) {
    const QString directory = downloadDirectory_;
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        request->cancel();
        desktop_->notifyDownload(request->suggestedFileName(), false);
        return;
    }
    const QString name = uniqueDownloadName(request->suggestedFileName(), QDir(directory), reserved_);
    const QString path = QDir(directory).filePath(name);
    reserved_.insert(name);
    request->setDownloadDirectory(directory);
    request->setDownloadFileName(name);
    connect(request, &QWebEngineDownloadRequest::isFinishedChanged, this,
            [this, request, name, path] {
                if (!request->isFinished() || !reserved_.contains(name)) {
                    return;
                }
                reserved_.remove(name);
                const bool success = request->state() == QWebEngineDownloadRequest::DownloadCompleted &&
                                     QFileInfo(path).isFile();
                desktop_->notifyDownload(path, success);
            });
    request->accept();
}
