#pragma once

#include <QDir>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

class DesktopIntegration;
class QWebEngineDownloadRequest;
class QWebEngineProfile;

QString uniqueDownloadName(const QString &suggested, const QDir &directory,
                           const QSet<QString> &reserved);

class DownloadManager : public QObject {
    Q_OBJECT

public:
    explicit DownloadManager(QWebEngineProfile *profile, DesktopIntegration *desktop,
                             QString downloadDirectory = {}, QObject *parent = nullptr);
    bool hasActiveDownloads() const;
    void cancelActiveDownloads();

private:
    struct PendingDownload {
        QString name;
        QString path;
    };
    void handleDownload(QWebEngineDownloadRequest *request);
    DesktopIntegration *desktop_;
    QString downloadDirectory_;
    QSet<QString> reserved_;
    QHash<QWebEngineDownloadRequest *, PendingDownload> active_;
};
