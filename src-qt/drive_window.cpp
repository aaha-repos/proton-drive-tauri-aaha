#include "drive_window.h"

#include "browser_session.h"
#include "drive_page.h"

#include <QTimer>
#include <QCloseEvent>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMessageBox>
#include <QPointer>
#include <QPrintDialog>
#include <QPrinter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QWebEngineFrame>
#include <QWebEngineSettings>

namespace {
QString windowCaption(const QString &title) {
    const QString name = QGuiApplication::applicationDisplayName();
    const QString text = title.trimmed();
    // The preview name already includes the provider's base title.
    if (text.isEmpty() || text == QStringLiteral("about:blank")
        || name.startsWith(text + QStringLiteral(" ("))) {
        return name;
    }
    // Qt can append the display name on desktop platforms unless it is already last.
    if (text == name || text.endsWith(QLatin1Char(' ') + name)) {
        return text;
    }
    return text + QStringLiteral(" — ") + name;
}
} // namespace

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
    setWindowTitle(QGuiApplication::applicationDisplayName());
    resize(1360, 860);
    setMinimumSize(800, 560);
    if (popup) {
        setAttribute(Qt::WA_DeleteOnClose);
    }
    setCentralWidget(view_);
    view_->setPage(page_);
    page_->settings()->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, true);

    connect(page_, &QWebEnginePage::titleChanged, this, [this](const QString &title) {
        setWindowTitle(windowCaption(title));
    });
    connect(page_, &QWebEnginePage::windowCloseRequested, this, &DriveWindow::close);
    connect(page_, &QWebEnginePage::printRequested, this, &DriveWindow::printPage);
    connect(page_, &QWebEnginePage::printRequestedByFrame, this,
            &DriveWindow::saveFramePdf);
    if (popup) {
        connect(page_, &DrivePage::topLevelNavigationRejected, this, [this] {
            QTimer::singleShot(0, this, &DriveWindow::close);
        });
    }
}

DriveWindow::~DriveWindow() {
    alive_->store(false, std::memory_order_release);
}

DriveView *DriveWindow::view() const {
    return view_;
}

DrivePage *DriveWindow::page() const {
    return page_;
}

void DriveWindow::printPage() {
    if (printing_ || framePdfPending_) {
        return;
    }
    QScopedValueRollback printingGuard(printing_, true);
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    dialog.setWindowTitle(windowCaption(dialog.windowTitle()));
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
        QMessageBox::warning(this, windowCaption(QStringLiteral("Print failed")),
                             QStringLiteral("Could not print this document."));
    }
}

void DriveWindow::saveFramePdf(QWebEngineFrame frame) {
    if (printing_ || framePdfPending_) {
        return;
    }
    if (!frame.isValid()) {
        QMessageBox::warning(this, windowCaption(QStringLiteral("PDF export failed")),
                             QStringLiteral("The document is no longer available."));
        return;
    }
    framePdfPending_ = true;

    QString name = page_->title().trimmed();
    name.replace(QRegularExpression(QStringLiteral(R"([\\/:*?\"<>|])")),
                 QStringLiteral("_"));
    if (name.isEmpty() || name == QStringLiteral(".") || name == QStringLiteral("..")) {
        name = QStringLiteral("Document");
    }
    const QString downloads = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString suggested = QDir(downloads.isEmpty() ? QDir::homePath() : downloads)
                                  .filePath(name.left(120) + QStringLiteral(".pdf"));
    QFileDialog dialog(this, windowCaption(QStringLiteral("Save document as PDF")), suggested,
                       QStringLiteral("PDF files (*.pdf)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("pdf"));
    dialog.setSupportedSchemes({QStringLiteral("file")});
    if (dialog.exec() != QDialog::Accepted) {
        framePdfPending_ = false;
        return;
    }
    const QString path = dialog.selectedFiles().value(0);
    if (path.isEmpty() || !QFileInfo(path).isAbsolute() || !frame.isValid()) {
        framePdfPending_ = false;
        QMessageBox::warning(this, windowCaption(QStringLiteral("PDF export failed")),
                             QStringLiteral("The selected document or location is unavailable."));
        return;
    }
    const QFileInfo selected(path);
    if (selected.isSymLink()) {
        framePdfPending_ = false;
        QMessageBox::warning(this, windowCaption(QStringLiteral("PDF export not saved")),
                             QStringLiteral("Choose a regular file instead of a symbolic link."));
        return;
    }
    const bool replacementConfirmed = selected.exists();
    QPointer<DriveWindow> owner(this);
    const auto alive = alive_;
    frame.printToPdf([owner, alive, path, replacementConfirmed](const QByteArray &pdf) {
        if (!alive->load(std::memory_order_acquire) || !owner) {
            return;
        }
        bool saved = false;
        bool newPathCollision = false;
        if (pdf.isEmpty()) {
            // A destroyed or navigated frame can complete with an empty result.
        } else if (replacementConfirmed) {
            // The save dialog already asked for permission to replace this file.
            if (!QFileInfo(path).isSymLink()) {
                QSaveFile output(path);
                saved = output.open(QIODevice::WriteOnly)
                        && output.write(pdf) == pdf.size() && output.commit();
            }
        } else {
            // NewOnly makes the no-overwrite decision atomic if another process
            // creates the path after the save dialog closes.
            QFile output(path);
            if (output.open(QIODevice::WriteOnly | QIODevice::NewOnly,
                            QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
                const bool written = output.write(pdf) == pdf.size() && output.flush();
                output.close();
                saved = written && output.error() == QFileDevice::NoError;
                if (!saved) {
                    output.remove();
                }
            } else {
                const QFileInfo current(path);
                newPathCollision = current.exists() || current.isSymLink();
            }
        }

        owner->framePdfPending_ = false;
        if (newPathCollision) {
            QMessageBox::warning(owner, windowCaption(QStringLiteral("PDF export not saved")),
                                 QStringLiteral("A file now exists at the selected location. Choose another name."));
        } else if (!saved) {
            QMessageBox::warning(owner, windowCaption(QStringLiteral("PDF export failed")),
                                 QStringLiteral("Could not save the PDF."));
        }
    });
}

void DriveWindow::closeEvent(QCloseEvent *event) {
    if (printing_ || framePdfPending_) {
        event->ignore();
        return;
    }
    // Proton can prepare a transfer in-page before Qt emits downloadRequested.
    if (session_->isLastVisibleWindow(this)) {
        const bool activeDownload = session_->hasActiveDownloads();
        const QString title = activeDownload ? QStringLiteral("Download in progress")
                                             : QStringLiteral("Close window?");
        const QString warning = activeDownload
            ? QStringLiteral("Downloads are still in progress. Cancel them and close %1?")
            : QStringLiteral("Closing the last %1 window may interrupt in-progress transfers or unsaved changes. Close anyway?");
        const auto answer = QMessageBox::question(
            this, windowCaption(title), warning.arg(QGuiApplication::applicationDisplayName()),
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
