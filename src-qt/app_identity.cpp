// SPDX-License-Identifier: Apache-2.0
#include "app_identity.h"

#include <QGuiApplication>
#include <QIcon>

AppIdentity appIdentity(AppEdition edition) {
    const QString name = edition == AppEdition::Production
                             ? QStringLiteral("proton-drive-aaha")
                             : QStringLiteral("proton-drive-aaha-qt-preview");
    const QString displayName = edition == AppEdition::Production
                                    ? QStringLiteral("AAHA Drive")
                                    : QStringLiteral("Proton Drive (AAHA Qt Preview)");
    return {name, displayName, name, name, QStringLiteral("aaha-proton-drive-qt")};
}

void AppIdentity::apply() const {
    QCoreApplication::setApplicationName(applicationName);
    QGuiApplication::setApplicationDisplayName(displayName);
    QGuiApplication::setDesktopFileName(desktopFileName);
    QGuiApplication::setWindowIcon(QIcon::fromTheme(iconName));
}
