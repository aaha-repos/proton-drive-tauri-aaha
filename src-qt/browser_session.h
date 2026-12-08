#pragma once

#include <QObject>
#include <QString>

#include <memory>

class QWebEngineProfile;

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

private:
    std::unique_ptr<QWebEngineProfile> profile_;
};
