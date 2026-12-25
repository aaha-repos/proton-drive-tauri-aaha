#include "drive_page.h"

#include "navigation_policy.h"

#include <QDesktopServices>
#include <QGuiApplication>
#include <QMessageBox>
#include <QWebEngineCertificateError>
#include <QWebEngineFileSystemAccessRequest>
#include <QWebEnginePermission>
#include <QWebEngineProfile>
#include <QWebEngineScript>
#include <QWebEngineScriptCollection>

namespace {
QWebEngineScript folderPickerFilter() {
    // Drive #4. Qt WebEngine 6.140.1 appends a synthetic parent "/." for
    // each subdirectory after chooseFiles() returns. Keep the original File
    // objects and relative paths. The renderer sends nothing back to C++.
    QWebEngineScript script;
    script.setName(QStringLiteral("AAHA Drive folder picker"));
    script.setWorldId(QWebEngineScript::ApplicationWorld);
    script.setRunsOnSubFrames(false);
    script.setInjectionPoint(QWebEngineScript::DocumentReady);
    script.setSourceCode(QStringLiteral(R"JS(
        (() => {
            if (location.protocol !== 'https:' || location.origin !== 'https://drive.proton.me') return;
            const isMarker = file => file.name === '.' && file.webkitRelativePath.endsWith('/.');
            window.addEventListener('input', event => {
                const input = event.target;
                if (!event.isTrusted || !(input instanceof HTMLInputElement) ||
                    input.type !== 'file' || !input.webkitdirectory) return;
                const files = input.files;
                if (!Array.prototype.some.call(files, isMarker)) return;
                const kept = new DataTransfer();
                for (const file of files) {
                    if (!isMarker(file) && !kept.items.add(file)) return;
                }
                input.files = kept.files;
            }, true);
        })();
    )JS"));
    return script;
}
} // namespace

DrivePage::DrivePage(QWebEngineProfile *profile, bool popupBootstrap, QObject *parent)
    : QWebEnginePage(profile, parent), allowBlankBootstrap_(popupBootstrap) {
    scripts().insert(folderPickerFilter());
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
