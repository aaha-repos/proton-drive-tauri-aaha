#pragma once

#include <QDBusConnection>
#include <QHash>
#include <QObject>
#include <QString>

struct DownloadNotice {
    QString summary;
    QString body;
    bool offerReveal;
};

DownloadNotice downloadNotice(const QString &path, bool success);
QString notificationBodyMarkup(const QString &plain);

class DesktopIntegration : public QObject {
    Q_OBJECT

public:
    explicit DesktopIntegration(QDBusConnection bus = QDBusConnection::sessionBus(),
                                QObject *parent = nullptr);
    void notifyDownload(const QString &path, bool success);

signals:
    void fallbackNotice(const QString &body);

private slots:
    void onActionInvoked(uint id, const QString &action);
    void onNotificationClosed(uint id, uint reason);

private:
    QDBusConnection bus_;
    QHash<uint, QString> revealById_;
};
