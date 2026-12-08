#include "browser_session.h"
#include "drive_page.h"
#include "drive_window.h"

#include <QPointer>
#include <QApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWebEngineProfile>

class ExposedDrivePage : public DrivePage {
public:
    using DrivePage::DrivePage;
    using DrivePage::acceptNavigationRequest;
    void sendConsoleSentinel() {
        javaScriptConsoleMessage(QWebEnginePage::WarningMessageLevel,
                                 QStringLiteral("PRIVATE_SENTINEL_CONTENT"), 7,
                                 QStringLiteral("https://drive.proton.me/PRIVATE_SENTINEL_URL"));
    }
};

namespace {
QStringList *capturedMessages = nullptr;
void captureQtMessage(QtMsgType, const QMessageLogContext &, const QString &message) {
    if (capturedMessages) {
        capturedMessages->append(message);
    }
}
} // namespace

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
    void pageConsoleDoesNotLogContentOrSource();
    void closingMainWindowOffersAChoiceForActiveDownload();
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

void DriveWindowTest::pageConsoleDoesNotLogContentOrSource() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.path() + "/data", dir.path() + "/cache"));
    ExposedDrivePage page(session.profile(), false);
    QStringList messages;
    capturedMessages = &messages;
    const QtMessageHandler previous = qInstallMessageHandler(captureQtMessage);
    page.sendConsoleSentinel();
    qInstallMessageHandler(previous);
    capturedMessages = nullptr;
    const QString joined = messages.join(QLatin1Char(' '));
    QVERIFY(!joined.contains(QStringLiteral("PRIVATE_SENTINEL_CONTENT")));
    QVERIFY(!joined.contains(QStringLiteral("PRIVATE_SENTINEL_URL")));
}

void DriveWindowTest::closingMainWindowOffersAChoiceForActiveDownload() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")),
                           dir.filePath("Downloads"));
    DriveWindow *window = session.createWindow(false);
    window->show();
    QWebEnginePage page(session.profile());
    QSignalSpy requests(session.profile(), &QWebEngineProfile::downloadRequested);
    QSignalSpy loaded(&page, &QWebEnginePage::loadFinished);
    page.setHtml(QStringLiteral("<a id='file' download='sample.txt' href='data:text/plain,hello%20Qt'>Save</a>"));
    QTRY_VERIFY_WITH_TIMEOUT(!loaded.isEmpty(), 5000);
    QVERIFY(loaded.first().first().toBool());
    bool sawPrompt = false;
    bool stayedOpen = false;
    connect(session.profile(), &QWebEngineProfile::downloadRequested, &page, [&] {
        QVERIFY(session.hasActiveDownloads());
        QTimer timer;
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                sawPrompt = true;
                if (auto *button = box->button(QMessageBox::No)) {
                    button->click();
                    timer.stop();
                }
            }
        });
        timer.start(10);
        stayedOpen = !window->close();
        timer.stop();
    });
    page.runJavaScript(QStringLiteral("document.getElementById('file').click()"));
    QTRY_VERIFY_WITH_TIMEOUT(!requests.isEmpty(), 5000);
    QVERIFY(sawPrompt);
    QVERIFY(stayedOpen);
    QVERIFY(window->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(!session.hasActiveDownloads(), 5000);
    QVERIFY(window->close());
}

QTEST_MAIN(DriveWindowTest)
#include "test_drive_window.moc"
