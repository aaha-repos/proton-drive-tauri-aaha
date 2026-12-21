// SPDX-License-Identifier: Apache-2.0
#include "app_identity.h"
#include "browser_session.h"

#include <QTest>

class AppIdentityTest : public QObject {
    Q_OBJECT

private slots:
    void identitiesAndSharedProfile();
};

void AppIdentityTest::identitiesAndSharedProfile() {
    const AppIdentity preview = appIdentity(AppEdition::Preview);
    const AppIdentity production = appIdentity(AppEdition::Production);
    QCOMPARE(preview.applicationName, QStringLiteral("proton-drive-aaha-qt-preview"));
    QCOMPARE(preview.displayName, QStringLiteral("Proton Drive (AAHA Qt Preview)"));
    QCOMPARE(preview.desktopFileName, preview.applicationName);
    QCOMPARE(preview.iconName, preview.applicationName);
    QCOMPARE(production.applicationName, QStringLiteral("proton-drive-aaha"));
    QCOMPARE(production.displayName, QStringLiteral("AAHA Drive"));
    QCOMPARE(production.desktopFileName, production.applicationName);
    QCOMPARE(production.iconName, production.applicationName);
    QCOMPARE(preview.socketName, QStringLiteral("aaha-proton-drive-qt"));
    QCOMPARE(production.socketName, preview.socketName);

    const ProfilePaths paths = profilePaths(QStringLiteral("/tmp/aaha-data"),
                                            QStringLiteral("/tmp/aaha-cache"));
    QCOMPARE(paths.storage, QStringLiteral("/tmp/aaha-data/aaha/proton-drive-qt/storage"));
    QCOMPARE(paths.cache, QStringLiteral("/tmp/aaha-cache/aaha/proton-drive-qt/cache"));
}

QTEST_GUILESS_MAIN(AppIdentityTest)
#include "test_app_identity.moc"
