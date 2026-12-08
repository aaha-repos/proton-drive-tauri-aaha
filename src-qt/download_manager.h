#pragma once

#include <QDir>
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

private:
    void handleDownload(QWebEngineDownloadRequest *request);
    DesktopIntegration *desktop_;
    QString downloadDirectory_;
    QSet<QString> reserved_;
};
