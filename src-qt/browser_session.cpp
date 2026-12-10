#include "browser_session.h"
#include "desktop_integration.h"
#include "download_manager.h"
#include "drive_window.h"

#include <QDir>
#include <QFile>
#include <QStatusBar>
#include <QWebEngineProfile>

#include <stdexcept>

namespace {
void preparePrivateDirectory(const QString &path) {
    const auto privatePermissions = QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                                    QFile::ReadUser | QFile::WriteUser | QFile::ExeUser;
    if (!QDir().mkpath(path) || !QFile::setPermissions(path, privatePermissions)) {
        throw std::runtime_error("Could not prepare private Qt profile directory");
    }
}
} // namespace

ProfilePaths profilePaths(const QString &genericData, const QString &genericCache) {
    return {
        QDir(genericData).filePath(QStringLiteral("aaha/proton-drive-qt/storage")),
        QDir(genericCache).filePath(QStringLiteral("aaha/proton-drive-qt/cache")),
    };
}

BrowserSession::BrowserSession(ProfilePaths paths, QString downloadDirectory, QObject *parent)
    : QObject(parent),
      profile_(std::make_unique<QWebEngineProfile>(QStringLiteral("aaha-proton-drive-qt"))) {
    preparePrivateDirectory(paths.storage);
    preparePrivateDirectory(paths.cache);
    profile_->setPersistentStoragePath(paths.storage);
    profile_->setCachePath(paths.cache);
    profile_->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
    profile_->setPersistentCookiesPolicy(QWebEngineProfile::ForcePersistentCookies);
    profile_->setPersistentPermissionsPolicy(QWebEngineProfile::PersistentPermissionsPolicy::AskEveryTime);
    profile_->setPushServiceEnabled(false);
    desktop_ = std::make_unique<DesktopIntegration>();
    downloads_ = std::make_unique<DownloadManager>(profile_.get(), desktop_.get(),
                                                    std::move(downloadDirectory));
    connect(desktop_.get(), &DesktopIntegration::fallbackNotice, this,
            [this](const QString &message) {
                for (const QPointer<DriveWindow> &window : std::as_const(windows_)) {
                    if (window) {
                        window->statusBar()->showMessage(message, 8000);
                    }
                }
            });
}

BrowserSession::~BrowserSession() {
    for (const QPointer<DriveWindow> &window : std::as_const(windows_)) {
        delete window;
    }
}

QWebEngineProfile *BrowserSession::profile() const {
    return profile_.get();
}

DriveWindow *BrowserSession::createWindow(bool popup) {
    auto *window = new DriveWindow(this, popup);
    windows_.append(window);
    return window;
}

bool BrowserSession::hasActiveDownloads() const {
    return downloads_->hasActiveDownloads();
}

bool BrowserSession::isLastVisibleWindow(const DriveWindow *closing) const {
    if (!closing || !closing->isVisible()) {
        return false;
    }
    for (const QPointer<DriveWindow> &window : windows_) {
        if (window && window != closing && window->isVisible()) {
            return false;
        }
    }
    return true;
}

void BrowserSession::cancelActiveDownloads() {
    downloads_->cancelActiveDownloads();
}
