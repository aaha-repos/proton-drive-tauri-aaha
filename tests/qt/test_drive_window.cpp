#include "browser_session.h"
#include "drive_page.h"
#include "drive_window.h"

#include <QPointer>
#include <QApplication>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWebEngineProfile>
#include <QWebEngineFrame>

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

struct CloseAttempt {
    bool closed;
    bool sawPrompt;
    bool clickedChoice;
};

CloseAttempt closeChoosing(DriveWindow *window, QMessageBox::StandardButton choice) {
    bool sawPrompt = false;
    bool clickedChoice = false;
    QTimer clicker;
    QObject::connect(&clicker, &QTimer::timeout, &clicker, [&] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            sawPrompt = true;
            if (auto *button = box->button(choice)) {
                clickedChoice = true;
                button->click();
                clicker.stop();
            }
        }
    });
    QTimer watchdog;
    watchdog.setSingleShot(true);
    QObject::connect(&watchdog, &QTimer::timeout, &watchdog, [] {
        if (auto *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    clicker.start(10);
    watchdog.start(2000);
    const bool closed = window->close();
    clicker.stop();
    watchdog.stop();
    return {closed, sawPrompt, clickedChoice};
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
    void popupPrintRequestOpensDesktopDialog();
    void popupFramePrintRequestOpensPdfSaveDialog();
    void closingMainWindowOffersAChoiceForActiveDownload();
    void closingLastMainWindowWarnsBeforeBrowserDownloadStarts();
    void closingLastPopupWindowWarnsWhenMainIsHidden();
    void closingNonLastPopupDoesNotCancelSessionDownload();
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
    DriveWindow *main = session.createWindow(false);
    main->show();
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

void DriveWindowTest::popupPrintRequestOpensDesktopDialog() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")));
    DriveWindow *window = session.createWindow(true);
    window->show();

    // A local data: fixture cannot load through DrivePage's top-level navigation policy.
    // Emit the Qt signal that window.print() sends to the owning page instead.
    QSignalSpy request(window->page(), &QWebEnginePage::printRequested);
    bool sawDialog = false;
    QTimer observer;
    QObject::connect(&observer, &QTimer::timeout, &observer, [&] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            dialog && dialog->inherits("QPrintDialog")) {
            sawDialog = true;
            dialog->reject();
            observer.stop();
        }
    });
    // A modal exec() blocks the assertion below; always release an unexpected dialog.
    QTimer watchdog;
    watchdog.setSingleShot(true);
    QObject::connect(&watchdog, &QTimer::timeout, &watchdog, [] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            dialog->reject();
        }
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *dialog = qobject_cast<QDialog *>(widget);
                dialog && dialog->isVisible() && dialog->isModal()) {
                dialog->reject();
            }
        }
    });
    watchdog.start(5000);
    observer.start(10);
    QVERIFY(QMetaObject::invokeMethod(window->page(), "printRequested", Qt::DirectConnection));
    QCOMPARE(request.count(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(sawDialog, 3000);
    observer.stop();
    watchdog.stop();
}

void DriveWindowTest::popupFramePrintRequestOpensPdfSaveDialog() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")));
    DriveWindow *popup = session.createWindow(true);
    popup->show();

    QSignalSpy loaded(popup->page(), &QWebEnginePage::loadFinished);
    popup->page()->setUrl(QUrl(QStringLiteral("about:blank")));
    QTRY_VERIFY_WITH_TIMEOUT(!loaded.isEmpty(), 5000);
    QVERIFY(loaded.first().first().toBool());
    const QWebEngineFrame frame = popup->page()->mainFrame();
    QVERIFY(frame.isValid());
    QSignalSpy request(popup->page(), &QWebEnginePage::printRequestedByFrame);
    bool sawSaveDialog = false;
    QTimer observer;
    QObject::connect(&observer, &QTimer::timeout, &observer, [&] {
        if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
            sawSaveDialog = dialog->acceptMode() == QFileDialog::AcceptSave
                            && dialog->defaultSuffix() == QStringLiteral("pdf")
                            && dialog->supportedSchemes() == QStringList{QStringLiteral("file")};
            dialog->reject();
            observer.stop();
        }
    });
    QTimer watchdog;
    watchdog.setSingleShot(true);
    QObject::connect(&watchdog, &QTimer::timeout, &watchdog, [] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            dialog->reject();
        }
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *dialog = qobject_cast<QDialog *>(widget);
                dialog && dialog->isVisible() && dialog->isModal()) {
                dialog->reject();
            }
        }
    });
    watchdog.start(5000);
    observer.start(10);
    QVERIFY(QMetaObject::invokeMethod(popup->page(), "printRequestedByFrame",
                                      Qt::DirectConnection, Q_ARG(QWebEngineFrame, frame)));
    QCOMPARE(request.count(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(sawSaveDialog, 3000);
    observer.stop();
    watchdog.stop();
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
    const CloseAttempt exit = closeChoosing(window, QMessageBox::Yes);
    QVERIFY(exit.sawPrompt);
    QVERIFY(exit.clickedChoice);
    QVERIFY(exit.closed);
}

void DriveWindowTest::closingLastMainWindowWarnsBeforeBrowserDownloadStarts() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")));
    DriveWindow *window = session.createWindow(false);
    window->show();
    QSignalSpy browserDownloads(session.profile(), &QWebEngineProfile::downloadRequested);
    QVERIFY(!session.hasActiveDownloads());

    const CloseAttempt attempt = closeChoosing(window, QMessageBox::No);
    QVERIFY(attempt.sawPrompt);
    QVERIFY(attempt.clickedChoice);
    QVERIFY(!attempt.closed);
    QVERIFY(window->isVisible());
    QCOMPARE(browserDownloads.count(), 0);
}

void DriveWindowTest::closingLastPopupWindowWarnsWhenMainIsHidden() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")));
    DriveWindow *main = session.createWindow(false);
    DriveWindow *popup = session.createWindow(true);
    main->show();
    popup->show();
    QVERIFY(main->close());
    QVERIFY(!main->isVisible());
    QPointer<DriveWindow> lifetime(popup);

    const CloseAttempt attempt = closeChoosing(popup, QMessageBox::No);
    QVERIFY(attempt.sawPrompt);
    QVERIFY(attempt.clickedChoice);
    QVERIFY(!attempt.closed);
    QVERIFY(!lifetime.isNull());
    QVERIFY(popup->isVisible());
}

void DriveWindowTest::closingNonLastPopupDoesNotCancelSessionDownload() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString downloads = dir.filePath("Downloads");
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")), downloads);
    DriveWindow *main = session.createWindow(false);
    DriveWindow *popup = session.createWindow(true);
    main->show();
    popup->show();
    QWebEnginePage page(session.profile());
    QSignalSpy loaded(&page, &QWebEnginePage::loadFinished);
    page.setHtml(QStringLiteral("<a id='file' download='keep.txt' href='data:text/plain,keep%20download'>Save</a>"));
    QTRY_VERIFY_WITH_TIMEOUT(!loaded.isEmpty(), 5000);
    QVERIFY(loaded.first().first().toBool());

    bool attempted = false;
    CloseAttempt attempt{false, false, false};
    connect(session.profile(), &QWebEngineProfile::downloadRequested, &page, [&] {
        QVERIFY(session.hasActiveDownloads());
        attempt = closeChoosing(popup, QMessageBox::Yes);
        attempted = true;
    });
    page.runJavaScript(QStringLiteral("document.getElementById('file').click()"));
    QTRY_VERIFY_WITH_TIMEOUT(attempted, 5000);
    QVERIFY(!attempt.sawPrompt);
    QVERIFY(attempt.closed);
    QVERIFY(main->isVisible());
    const QString saved = QDir(downloads).filePath(QStringLiteral("keep.txt"));
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(saved).isFile(), 5000);
}

QTEST_MAIN(DriveWindowTest)
#include "test_drive_window.moc"
