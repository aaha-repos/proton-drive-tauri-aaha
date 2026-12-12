#include "app_identity.h"
#include "browser_session.h"
#include "drive_window.h"
#include "single_instance.h"

#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QMessageBox>
#include <QStandardPaths>

#include <exception>
#include <cstdio>

int main(int argc, char **argv) {
    if (argc != 1) {
        std::fputs("Command-line options are not supported.\n", stderr);
        return 2;
    }
    qunsetenv("QTWEBENGINE_REMOTE_DEBUGGING");
    qunsetenv("QTWEBENGINE_DISABLE_SANDBOX");
    qunsetenv("QTWEBENGINE_CHROMIUM_FLAGS");

    QApplication app(argc, argv);
    const AppIdentity identity = appIdentity(
#ifdef AAHA_PRODUCTION
        AppEdition::Production
#else
        AppEdition::Preview
#endif
    );
    QCoreApplication::setOrganizationName(QStringLiteral("AAHA"));
    QCoreApplication::setApplicationName(identity.applicationName);
    QGuiApplication::setDesktopFileName(identity.desktopFileName);
    app.setWindowIcon(QIcon::fromTheme(identity.iconName));

    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty() || !QDir(runtime).exists()) {
        QMessageBox::critical(nullptr, QStringLiteral("Proton Drive"),
                              QStringLiteral("A private runtime directory is required to open the Qt profile safely."));
        return 1;
    }
    SingleInstance instance(QDir(runtime).filePath(identity.socketName));
    if (!instance.acquireOrActivate()) {
        return 0;
    }

    try {
        BrowserSession session(profilePaths(
            QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation),
            QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)));
        DriveWindow *window = session.createWindow(false);
        QObject::connect(&instance, &SingleInstance::activationRequested, window, [window] {
            window->showNormal();
            window->raise();
            window->activateWindow();
        });
        window->view()->load(QUrl(QStringLiteral("https://drive.proton.me/")));
        window->show();
        return app.exec();
    } catch (const std::exception &) {
        QMessageBox::critical(nullptr, QStringLiteral("Proton Drive"),
                              QStringLiteral("The private Qt profile could not be opened."));
        return 1;
    }
}
