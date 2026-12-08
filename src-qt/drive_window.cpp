#include "drive_window.h"

#include "browser_session.h"
#include "drive_page.h"

#include <QTimer>
#include <QCloseEvent>
#include <QMessageBox>
#include <QWebEngineSettings>

DriveView::DriveView(BrowserSession *session, QWidget *parent)
    : QWebEngineView(parent), session_(session) {}

QWebEngineView *DriveView::createWindow(QWebEnginePage::WebWindowType type) {
    Q_UNUSED(type)
    DriveWindow *popup = session_->createWindow(true);
    popup->show();
    return popup->view();
}

DriveWindow::DriveWindow(BrowserSession *session, bool popup, QWidget *parent)
    : QMainWindow(parent),
      session_(session),
      popup_(popup),
      view_(new DriveView(session, this)),
      page_(new DrivePage(session->profile(), popup, view_)) {
    setWindowTitle(QStringLiteral("Proton Drive"));
    resize(1360, 860);
    setMinimumSize(800, 560);
    if (popup) {
        setAttribute(Qt::WA_DeleteOnClose);
    }
    setCentralWidget(view_);
    view_->setPage(page_);
    page_->settings()->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, true);

    connect(page_, &QWebEnginePage::titleChanged, this, [this](const QString &title) {
        setWindowTitle(title.trimmed().isEmpty() ? QStringLiteral("Proton Drive") : title);
    });
    connect(page_, &QWebEnginePage::windowCloseRequested, this, &DriveWindow::close);
    if (popup) {
        connect(page_, &DrivePage::topLevelNavigationRejected, this, [this] {
            QTimer::singleShot(0, this, &DriveWindow::close);
        });
    }
}

DriveView *DriveWindow::view() const {
    return view_;
}

DrivePage *DriveWindow::page() const {
    return page_;
}

void DriveWindow::closeEvent(QCloseEvent *event) {
    if (!popup_ && session_->hasActiveDownloads()) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Download in progress"),
            QStringLiteral("Downloads are still in progress. Cancel them and close?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        session_->cancelActiveDownloads();
    }
    QMainWindow::closeEvent(event);
}
