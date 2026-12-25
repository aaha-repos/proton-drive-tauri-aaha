#include "app_identity.h"
#include "browser_session.h"
#include "desktop_integration.h"
#include "download_manager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWebEnginePage>

#include <unistd.h>

class DownloadManagerTest : public QObject {
    Q_OBJECT

private slots:
    void existingAndActiveNamesAreNotReused();
    void danglingSymlinkNameIsNotReused();
    void suggestedPathCannotEscapeDownloads();
    void noticesReportActualOutcomeWithoutAccountData();
    void fallbackNoticeRemovesFilenameControls();
    void notificationBodyEscapesMarkupAndControls();
    void notificationDesktopIdentityMatchesEdition();
    void missingNotificationBusFallsBackImmediately();
    void anonymousDataDownloadUsesTheSessionManager();
};

void DownloadManagerTest::existingAndActiveNamesAreNotReused() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile existing(dir.filePath(QStringLiteral("report.pdf")));
    QVERIFY(existing.open(QIODevice::WriteOnly));
    existing.write("old");
    existing.close();
    const QDir downloads(dir.path());
    QCOMPARE(uniqueDownloadName(QStringLiteral("report.pdf"), downloads, {}),
             QStringLiteral("report (1).pdf"));
    QCOMPARE(uniqueDownloadName(QStringLiteral("report.pdf"), downloads,
                                {QStringLiteral("report (1).pdf")}),
             QStringLiteral("report (2).pdf"));
    QVERIFY(existing.open(QIODevice::ReadOnly));
    QCOMPARE(existing.readAll(), QByteArray("old"));
}

void DownloadManagerTest::danglingSymlinkNameIsNotReused() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString link = dir.filePath(QStringLiteral("sample.txt"));
    const QByteArray native = link.toLocal8Bit();
    QCOMPARE(::symlink("missing-target.txt", native.constData()), 0);
    QVERIFY(QFileInfo(link).isSymbolicLink());
    QCOMPARE(uniqueDownloadName(QStringLiteral("sample.txt"), QDir(dir.path()), {}),
             QStringLiteral("sample (1).txt"));
}

void DownloadManagerTest::suggestedPathCannotEscapeDownloads() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QDir downloads(dir.path());
    QCOMPARE(uniqueDownloadName(QStringLiteral("../../secret.txt"), downloads, {}),
             QStringLiteral("secret.txt"));
    QCOMPARE(uniqueDownloadName(QStringLiteral("..\\..\\secret.txt"), downloads, {}),
             QStringLiteral("secret.txt"));
    QCOMPARE(uniqueDownloadName(QString(), downloads, {}), QStringLiteral("download"));
}

void DownloadManagerTest::noticesReportActualOutcomeWithoutAccountData() {
    const DownloadNotice success = downloadNotice(QStringLiteral("/home/u/Downloads/report.pdf"), true);
    QCOMPARE(success.summary, QStringLiteral("Download complete"));
    QCOMPARE(success.body, QStringLiteral("report.pdf saved to Downloads"));
    QVERIFY(success.offerReveal);
    const DownloadNotice failure = downloadNotice(QStringLiteral("/home/u/Downloads/report.pdf"), false);
    QCOMPARE(failure.summary, QStringLiteral("Download failed"));
    QCOMPARE(failure.body, QStringLiteral("report.pdf could not be saved"));
    QVERIFY(!failure.offerReveal);
    QVERIFY(!success.body.contains(QStringLiteral("/home/u/")));
    QVERIFY(!failure.body.contains(QStringLiteral("https://")));
}

void DownloadManagerTest::fallbackNoticeRemovesFilenameControls() {
    const DownloadNotice notice = downloadNotice(QStringLiteral("/tmp/bad\nname.pdf"), false);
    QCOMPARE(notice.body, QStringLiteral("bad name.pdf could not be saved"));
}

void DownloadManagerTest::notificationBodyEscapesMarkupAndControls() {
    const QString escaped = notificationBodyMarkup(
        QStringLiteral("<a href=\"https://evil.example\">file</a>&.txt"));
    QVERIFY(!escaped.contains(QLatin1Char('<')));
    QVERIFY(!escaped.contains(QLatin1Char('>')));
    QVERIFY(escaped.contains(QStringLiteral("&lt;a")));
    QVERIFY(escaped.contains(QStringLiteral("&amp;.txt")));
    QCOMPARE(notificationBodyMarkup(QStringLiteral("bad\nname.pdf")),
             QStringLiteral("bad name.pdf"));
}

void DownloadManagerTest::notificationDesktopIdentityMatchesEdition() {
    struct RestoreIdentity {
        QString application = QCoreApplication::applicationName();
        QString displayName = QGuiApplication::applicationDisplayName();
        QString desktopFile = QGuiApplication::desktopFileName();
        QIcon icon = QGuiApplication::windowIcon();
        ~RestoreIdentity() {
            QCoreApplication::setApplicationName(application);
            QGuiApplication::setApplicationDisplayName(displayName);
            QGuiApplication::setDesktopFileName(desktopFile);
            QGuiApplication::setWindowIcon(icon);
        }
    } restore;

    for (const auto edition : {AppEdition::Preview, AppEdition::Production}) {
        const AppIdentity identity = appIdentity(edition);
        identity.apply();
        for (const bool success : {true, false}) {
            const QDBusMessage message = downloadNotificationMessage(
                downloadNotice(QStringLiteral("/tmp/synthetic.txt"), success));
            QCOMPARE(message.member(), QStringLiteral("Notify"));
            const QVariantList args = message.arguments();
            QCOMPARE(args.size(), 8);
            QCOMPARE(args.at(0).toString(), identity.displayName);
            QCOMPARE(args.at(2).toString(), identity.iconName);
            QCOMPARE(args.at(6).toMap().value(QStringLiteral("desktop-entry")).toString(),
                     identity.desktopFileName);
        }
    }
}

void DownloadManagerTest::missingNotificationBusFallsBackImmediately() {
    QDBusConnection unavailable(QStringLiteral("aaha-no-such-bus"));
    DesktopIntegration desktop(unavailable);
    QSignalSpy fallback(&desktop, &DesktopIntegration::fallbackNotice);
    desktop.notifyDownload(QStringLiteral("/home/u/Downloads/report.pdf"), false);
    QCOMPARE(fallback.count(), 1);
    QCOMPARE(fallback.takeFirst().at(0).toString(),
             QStringLiteral("report.pdf could not be saved"));
}

void DownloadManagerTest::anonymousDataDownloadUsesTheSessionManager() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString downloads = dir.filePath(QStringLiteral("Downloads"));
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")), downloads);
    QWebEnginePage page(session.profile());
    QSignalSpy loaded(&page, &QWebEnginePage::loadFinished);
    page.setHtml(QStringLiteral("<a id='file' download='sample.txt' href='data:text/plain,hello%20Qt'>Save</a>"));
    QTRY_VERIFY_WITH_TIMEOUT(!loaded.isEmpty(), 5000);
    QVERIFY(loaded.first().first().toBool());
    page.runJavaScript(QStringLiteral("document.getElementById('file').click()"));
    const QString saved = QDir(downloads).filePath(QStringLiteral("sample.txt"));
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(saved).isFile(), 5000);
    QFile file(saved);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("hello Qt"));
}

QTEST_MAIN(DownloadManagerTest)
#include "test_download_manager.moc"
