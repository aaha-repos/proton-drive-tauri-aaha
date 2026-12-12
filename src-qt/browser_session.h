#pragma once

#include <QObject>
#include <QList>
#include <QPointer>
#include <QString>

#include <memory>

class QWebEngineProfile;
class DriveWindow;
class DesktopIntegration;
class DownloadManager;

struct ProfilePaths {
    QString storage;
    QString cache;
};

ProfilePaths profilePaths(const QString &genericData, const QString &genericCache);

class BrowserSession : public QObject {
    Q_OBJECT

public:
    explicit BrowserSession(ProfilePaths paths, QString downloadDirectory = {}, QObject *parent = nullptr);
    ~BrowserSession() override;
    QWebEngineProfile *profile() const;
    DriveWindow *createWindow(bool popup = false);
    bool hasActiveDownloads() const;
    bool isLastVisibleWindow(const DriveWindow *closing) const;
    void cancelActiveDownloads();

private:
    std::unique_ptr<QWebEngineProfile> profile_;
    std::unique_ptr<DesktopIntegration> desktop_;
    std::unique_ptr<DownloadManager> downloads_;
    QList<QPointer<DriveWindow>> windows_;
};
