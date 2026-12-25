#include "browser_session.h"
#include "drive_page.h"
#include "drive_window.h"

#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWebEngineFrame>

class FramePdfExportTest : public QObject {
    Q_OBJECT

private slots:
    void writesSyntheticPdf();
};

void FramePdfExportTest::writesSyntheticPdf() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BrowserSession session(profilePaths(dir.filePath("data"), dir.filePath("cache")));
    DriveWindow *popup = session.createWindow(true);
    popup->show();

    QSignalSpy loaded(popup->page(), &QWebEnginePage::loadFinished);
    popup->page()->setUrl(QUrl(QStringLiteral("about:blank")));
    QTRY_VERIFY_WITH_TIMEOUT(!loaded.isEmpty(), 5000);
    QVERIFY(loaded.first().first().toBool());
    QWebEngineFrame frame = popup->page()->mainFrame();
    QVERIFY(frame.isValid());
    bool contentReady = false;
    frame.runJavaScript(QStringLiteral("document.body.textContent = 'Synthetic PDF test';"),
                        [&](const QVariant &) { contentReady = true; });
    QTRY_VERIFY_WITH_TIMEOUT(contentReady, 5000);

    const QString pdfPath = dir.filePath(QStringLiteral("frame-export.pdf"));
    bool acceptedSaveDialog = false;
    bool validSaveDialog = false;
    QTimer picker;
    QObject::connect(&picker, &QTimer::timeout, &picker, [&] {
        if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
            validSaveDialog = dialog->acceptMode() == QFileDialog::AcceptSave
                              && dialog->defaultSuffix() == QStringLiteral("pdf")
                              && dialog->supportedSchemes() == QStringList{QStringLiteral("file")};
            // QFileDialog keeps the current filename when its visible editor
            // has focus. Ensure the test accepts only its intended temp file.
            if (QWidget *focused = dialog->focusWidget()) {
                focused->clearFocus();
            }
            dialog->selectFile(pdfPath);
            if (dialog->selectedFiles() != QStringList{pdfPath}) {
                picker.stop();
                dialog->reject();
                return;
            }
            acceptedSaveDialog = true;
            static_cast<QDialog *>(dialog)->accept();
            picker.stop();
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
    watchdog.start(10000);
    picker.start(10);
    QVERIFY(QMetaObject::invokeMethod(popup->page(), "printRequestedByFrame",
                                      Qt::DirectConnection, Q_ARG(QWebEngineFrame, frame)));
    QVERIFY(acceptedSaveDialog);
    QVERIFY(validSaveDialog);
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(pdfPath).size() > 8, 10000);
    QFile pdf(pdfPath);
    QVERIFY(pdf.open(QIODevice::ReadOnly));
    QCOMPARE(pdf.read(4), QByteArrayLiteral("%PDF"));
    picker.stop();
    watchdog.stop();
}

QTEST_MAIN(FramePdfExportTest)
#include "test_frame_pdf_export.moc"
