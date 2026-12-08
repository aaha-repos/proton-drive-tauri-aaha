#include "browser_session.h"
#include "drive_page.h"
#include "drive_window.h"

#include <QPointer>
#include <QTemporaryDir>
#include <QTest>

class ExposedDrivePage : public DrivePage {
public:
    using DrivePage::DrivePage;
    using DrivePage::acceptNavigationRequest;
};

class ExposedDriveView : public DriveView {
public:
    using DriveView::DriveView;
    using DriveView::createWindow;
};

class DriveWindowTest : public QObject {
    Q_OBJECT

private slots:
    void mainWindowUsesOwnedShell();
    void popupKeepsTheSharedProfileAndCloses();
    void popupBlankIsOnlyTheFirstNavigation();
    void everyPageGuardsTopLevelNavigation();
};

void DriveWindowTest::mainWindowUsesOwnedShell() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.path() + "/data", dir.path() + "/cache"));
    DriveWindow *window = session.createWindow(false);
    QVERIFY(window != nullptr);
    QCOMPARE(window->windowTitle(), QStringLiteral("Proton Drive"));
    QCOMPARE(window->size(), QSize(1360, 860));
    QCOMPARE(window->minimumSize(), QSize(800, 560));
    QCOMPARE(window->page()->profile(), session.profile());
}

void DriveWindowTest::popupKeepsTheSharedProfileAndCloses() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.path() + "/data", dir.path() + "/cache"));
    ExposedDriveView opener(&session);
    QWebEngineView *popupView = opener.createWindow(QWebEnginePage::WebBrowserTab);
    QVERIFY(popupView != nullptr);
    auto *popupWindow = qobject_cast<DriveWindow *>(popupView->window());
    QVERIFY(popupWindow != nullptr);
    QCOMPARE(popupWindow->page()->profile(), session.profile());
    QPointer<DriveWindow> lifetime(popupWindow);
    popupWindow->close();
    QTRY_VERIFY(lifetime.isNull());
}

void DriveWindowTest::popupBlankIsOnlyTheFirstNavigation() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.path() + "/data", dir.path() + "/cache"));
    ExposedDrivePage main(session.profile(), false);
    ExposedDrivePage popup(session.profile(), true);
    const QUrl blank(QStringLiteral("about:blank"));
    QVERIFY(!main.acceptNavigationRequest(blank, QWebEnginePage::NavigationTypeOther, true));
    QVERIFY(popup.acceptNavigationRequest(blank, QWebEnginePage::NavigationTypeOther, true));
    QVERIFY(!popup.acceptNavigationRequest(blank, QWebEnginePage::NavigationTypeOther, true));
}

void DriveWindowTest::everyPageGuardsTopLevelNavigation() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.path() + "/data", dir.path() + "/cache"));
    ExposedDrivePage main(session.profile(), false);
    ExposedDrivePage popup(session.profile(), true);
    const QUrl trusted(QStringLiteral("https://docs.proton.me/doc"));
    const QUrl local(QStringLiteral("file:///etc/passwd"));
    QVERIFY(main.acceptNavigationRequest(trusted, QWebEnginePage::NavigationTypeOther, true));
    QVERIFY(popup.acceptNavigationRequest(trusted, QWebEnginePage::NavigationTypeOther, true));
    QVERIFY(!main.acceptNavigationRequest(local, QWebEnginePage::NavigationTypeOther, true));
    QVERIFY(!popup.acceptNavigationRequest(local, QWebEnginePage::NavigationTypeOther, true));
}

QTEST_MAIN(DriveWindowTest)
#include "test_drive_window.moc"
