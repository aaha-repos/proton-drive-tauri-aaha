#include "desktop_integration.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>
#include <QVariantMap>

#include <utility>

namespace {
QString printableText(const QString &input) {
    QString display;
    display.reserve(input.size());
    for (const QChar character : input) {
        display.append(character.isPrint() && character.category() != QChar::Other_Format
                           ? character
                           : QLatin1Char(' '));
    }
    return display;
}
} // namespace

DownloadNotice downloadNotice(const QString &path, bool success) {
    const QString name = printableText(QFileInfo(path).fileName());
    if (success) {
        return {QStringLiteral("Download complete"),
                name.isEmpty() ? QStringLiteral("Saved to Downloads")
                               : name + QStringLiteral(" saved to Downloads"),
                !path.isEmpty()};
    }
    return {QStringLiteral("Download failed"),
            name.isEmpty() ? QStringLiteral("The file could not be saved")
                           : name + QStringLiteral(" could not be saved"),
            false};
}

QString notificationBodyMarkup(const QString &plain) {
    return printableText(plain).toHtmlEscaped();
}

QDBusMessage downloadNotificationMessage(const DownloadNotice &notice) {
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    const QStringList actions = notice.offerReveal
                                    ? QStringList{QStringLiteral("show"), QStringLiteral("Show in folder")}
                                    : QStringList{};
    QVariantMap hints;
    hints.insert(QStringLiteral("desktop-entry"), QGuiApplication::desktopFileName());
    message.setArguments({QGuiApplication::applicationDisplayName(),
                          QVariant::fromValue(uint(0)),
                          QCoreApplication::applicationName(),
                          notice.summary, notificationBodyMarkup(notice.body), actions, hints, -1});
    return message;
}

DesktopIntegration::DesktopIntegration(QDBusConnection bus, QObject *parent)
    : QObject(parent), bus_(std::move(bus)) {
    if (bus_.isConnected()) {
        bus_.connect(QStringLiteral("org.freedesktop.Notifications"),
                     QStringLiteral("/org/freedesktop/Notifications"),
                     QStringLiteral("org.freedesktop.Notifications"),
                     QStringLiteral("ActionInvoked"), this,
                     SLOT(onActionInvoked(uint,QString)));
        bus_.connect(QStringLiteral("org.freedesktop.Notifications"),
                     QStringLiteral("/org/freedesktop/Notifications"),
                     QStringLiteral("org.freedesktop.Notifications"),
                     QStringLiteral("NotificationClosed"), this,
                     SLOT(onNotificationClosed(uint,uint)));
    }
}

void DesktopIntegration::notifyDownload(const QString &path, bool success) {
    const DownloadNotice notice = downloadNotice(path, success);
    if (!bus_.isConnected()) {
        emit fallbackNotice(notice.body);
        return;
    }

    QDBusMessage message = downloadNotificationMessage(notice);
    auto *watcher = new QDBusPendingCallWatcher(bus_.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, watcher, path, notice] {
                QDBusPendingReply<uint> reply = *watcher;
                if (reply.isError()) {
                    emit fallbackNotice(notice.body);
                } else if (notice.offerReveal) {
                    revealById_.insert(reply.value(), path);
                }
                watcher->deleteLater();
            });
}

void DesktopIntegration::onActionInvoked(uint id, const QString &action) {
    if (action != QStringLiteral("show")) {
        return;
    }
    const QString path = revealById_.take(id);
    if (path.isEmpty()) {
        return;
    }
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.FileManager1"),
        QStringLiteral("/org/freedesktop/FileManager1"),
        QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("ShowItems"));
    message.setArguments({QStringList{QUrl::fromLocalFile(path).toString()}, QString()});
    auto *watcher = new QDBusPendingCallWatcher(bus_.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, path] {
        QDBusPendingReply<> reply = *watcher;
        if (reply.isError()) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
        }
        watcher->deleteLater();
    });
}

void DesktopIntegration::onNotificationClosed(uint id, uint) {
    revealById_.remove(id);
}
