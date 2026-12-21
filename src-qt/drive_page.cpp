#include "drive_page.h"

#include "navigation_policy.h"

#include <QDesktopServices>
#include <QGuiApplication>
#include <QMessageBox>
#include <QWebEngineCertificateError>
#include <QWebEngineFileSystemAccessRequest>
#include <QWebEnginePermission>
#include <QWebEngineProfile>

DrivePage::DrivePage(QWebEngineProfile *profile, bool popupBootstrap, QObject *parent)
    : QWebEnginePage(profile, parent), allowBlankBootstrap_(popupBootstrap) {
    connect(this, &QWebEnginePage::permissionRequested, this,
            [](QWebEnginePermission permission) { permission.deny(); });
    connect(this, &QWebEnginePage::fileSystemAccessRequested, this,
            [](QWebEngineFileSystemAccessRequest request) { request.reject(); });
    connect(this, &QWebEnginePage::certificateError, this,
            [](QWebEngineCertificateError error) {
                error.rejectCertificate();
                QMessageBox::warning(nullptr, QGuiApplication::applicationDisplayName(),
                                     QStringLiteral("The site's certificate could not be verified. Navigation was blocked."));
            });
}

bool DrivePage::acceptNavigationRequest(const QUrl &url, NavigationType, bool isMainFrame) {
    if (!isMainFrame) {
        return true;
    }

    const NavigationDecision decision = classifyTopLevel(url, allowBlankBootstrap_);
    if (decision == NavigationDecision::Internal) {
        allowBlankBootstrap_ = false;
        return true;
    }
    if (decision == NavigationDecision::External) {
        QDesktopServices::openUrl(url);
    }
    emit topLevelNavigationRejected();
    return false;
}

void DrivePage::javaScriptConsoleMessage(JavaScriptConsoleMessageLevel level,
                                         const QString &message, int lineNumber,
                                         const QString &sourceID) {
    Q_UNUSED(level)
    Q_UNUSED(message)
    Q_UNUSED(lineNumber)
    Q_UNUSED(sourceID)
}
