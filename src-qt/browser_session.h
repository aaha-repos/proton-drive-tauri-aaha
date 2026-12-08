#pragma once

#include <QObject>
#include <QList>
#include <QPointer>
#include <QString>

#include <memory>

class QWebEngineProfile;
class DriveWindow;

struct ProfilePaths {
    QString storage;
    QString cache;
};

ProfilePaths profilePaths(const QString &genericData, const QString &genericCache);

class BrowserSession : public QObject {
    Q_OBJECT

public:
    explicit BrowserSession(ProfilePaths paths, QObject *parent = nullptr);
    ~BrowserSession() override;
    QWebEngineProfile *profile() const;
    DriveWindow *createWindow(bool popup = false);

private:
    std::unique_ptr<QWebEngineProfile> profile_;
    QList<QPointer<DriveWindow>> windows_;
};
