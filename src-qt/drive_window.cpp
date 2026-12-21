#include "drive_window.h"

#include "browser_session.h"
#include "drive_page.h"

#include <QTimer>
#include <QCloseEvent>
#include <QEventLoop>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrinter>
#include <QScopedValueRollback>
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
    connect(page_, &QWebEnginePage::printRequested, this, &DriveWindow::printPage);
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

void DriveWindow::printPage() {
    if (printing_) {
        return;
    }
    QScopedValueRollback printingGuard(printing_, true);
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    dialog.setOption(QAbstractPrintDialog::PrintToFile);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    // WebEngine prints asynchronously. Keep the printer alive and block input until
    // printFinished, as in Qt's WebEngine PrintMe example.
    QEventLoop wait;
    bool finished = false;
    bool success = false;
    const auto connection = connect(view_, &QWebEngineView::printFinished, &wait,
                                    [&](bool ok) {
                                        success = ok;
                                        finished = true;
                                        wait.quit();
                                    });
    view_->print(&printer);
    if (!finished) {
        wait.exec(QEventLoop::ExcludeUserInputEvents);
    }
    disconnect(connection);
    if (!success) {
        QMessageBox::warning(this, QStringLiteral("Print failed"),
                             QStringLiteral("Could not print this document."));
    }
}

void DriveWindow::closeEvent(QCloseEvent *event) {
    if (printing_) {
        event->ignore();
        return;
    }
    // Proton can prepare a transfer in-page before Qt emits downloadRequested.
    if (session_->isLastVisibleWindow(this)) {
        const bool activeDownload = session_->hasActiveDownloads();
        const auto answer = QMessageBox::question(
            this, activeDownload ? QStringLiteral("Download in progress")
                                 : QStringLiteral("Close Proton Drive?"),
            activeDownload
                ? QStringLiteral("Downloads are still in progress. Cancel them and close?")
                : QStringLiteral("Closing the last Proton Drive window may interrupt in-progress transfers or unsaved changes. Close anyway?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        if (activeDownload) {
            session_->cancelActiveDownloads();
        }
    }
    QMainWindow::closeEvent(event);
}
