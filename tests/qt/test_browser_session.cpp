#include "browser_session.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include <QWebEngineProfile>

class BrowserSessionTest : public QObject {
    Q_OBJECT

private slots:
    void oneProfilePathAcrossEditions();
    void persistentProfileStartsWithoutPush();
};

void BrowserSessionTest::oneProfilePathAcrossEditions() {
    QCoreApplication::setApplicationName(QStringLiteral("proton-drive-aaha-qt-preview"));
    const ProfilePaths preview = profilePaths(QStringLiteral("/tmp/aaha-data"),
                                              QStringLiteral("/tmp/aaha-cache"));
    QCoreApplication::setApplicationName(QStringLiteral("proton-drive-aaha"));
    const ProfilePaths production = profilePaths(QStringLiteral("/tmp/aaha-data"),
                                                 QStringLiteral("/tmp/aaha-cache"));
    QCOMPARE(preview.storage, QStringLiteral("/tmp/aaha-data/aaha/proton-drive-qt/storage"));
    QCOMPARE(preview.cache, QStringLiteral("/tmp/aaha-cache/aaha/proton-drive-qt/cache"));
    QCOMPARE(preview.storage, production.storage);
    QCOMPARE(preview.cache, production.cache);
    QVERIFY(!preview.storage.contains(QStringLiteral("com.adamandhisagents.protondrive")));
    QVERIFY(!preview.storage.contains(QStringLiteral("simplebrowser")));
}

void BrowserSessionTest::persistentProfileStartsWithoutPush() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const ProfilePaths paths = profilePaths(dir.path() + QStringLiteral("/data"),
                                            dir.path() + QStringLiteral("/cache"));
    BrowserSession session(paths);
    auto *profile = session.profile();
    QVERIFY(profile != nullptr);
    QVERIFY(!profile->isOffTheRecord());
    QCOMPARE(profile->persistentStoragePath(), paths.storage);
    QCOMPARE(profile->cachePath(), paths.cache);
    QCOMPARE(profile->persistentCookiesPolicy(), QWebEngineProfile::ForcePersistentCookies);
    QCOMPARE(profile->persistentPermissionsPolicy(),
             QWebEngineProfile::PersistentPermissionsPolicy::AskEveryTime);
    QVERIFY(!profile->isPushServiceEnabled());
    const auto publicBits = QFile::ReadGroup | QFile::WriteGroup | QFile::ExeGroup |
                            QFile::ReadOther | QFile::WriteOther | QFile::ExeOther;
    QVERIFY(!(QFileInfo(paths.storage).permissions() & publicBits));
    QVERIFY(!(QFileInfo(paths.cache).permissions() & publicBits));
}

QTEST_MAIN(BrowserSessionTest)
#include "test_browser_session.moc"
