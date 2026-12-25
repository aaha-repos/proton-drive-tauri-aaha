// SPDX-License-Identifier: Apache-2.0
#include "drive_page.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWebEngineProfile>
#include <QWebEngineUrlRequestInterceptor>
#include <QWebEngineView>

namespace {
class Offline final : public QWebEngineUrlRequestInterceptor {
    void interceptRequest(QWebEngineUrlRequestInfo &request) override {
        request.block(request.requestUrl().scheme() != QStringLiteral("data"));
    }
};

// Replace only the human's directory choice. Qt enumerates the actual files.
class PickerPage final : public DrivePage {
public:
    using DrivePage::DrivePage;
    QString directory;

protected:
    QStringList chooseFiles(FileSelectionMode mode, const QStringList &, const QStringList &) override {
        return mode == FileSelectUploadFolder ? QStringList{directory} : QStringList{};
    }
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool mainFrame) override {
        // setHtml loads an inline document with a synthetic base URL.
        return url.scheme() == QStringLiteral("data")
               || DrivePage::acceptNavigationRequest(url, type, mainFrame);
    }
};
} // namespace

class FolderUploadTest : public QObject {
    Q_OBJECT
private slots:
    void pickerPreservesRealFiles_data();
    void pickerPreservesRealFiles();
};

void FolderUploadTest::pickerPreservesRealFiles_data() {
    QTest::addColumn<QString>("origin");
    QTest::addColumn<QStringList>("paths");
    QTest::addColumn<QString>("expected");
    const QString drive = QStringLiteral("https://drive.proton.me/");
    const QStringList mixed{"root.txt", ".keep.txt", "sub/nested.txt"};
    QTest::newRow("mixed") << drive << mixed
        << QStringLiteral("result:sample/.keep.txt=ok|sample/root.txt=ok|sample/sub/nested.txt=ok");
    QTest::newRow("nested-only") << drive << QStringList{"sub/nested.txt"}
        << QStringLiteral("result:sample/sub/nested.txt=ok");
    QTest::newRow("empty-directories") << drive << QStringList{} << QStringLiteral("result:");
    QTest::newRow("docs-unchanged") << QStringLiteral("https://docs.proton.me/") << mixed
        << QStringLiteral("result:original");
    QTest::newRow("other-port-unchanged") << QStringLiteral("https://drive.proton.me:8443/") << mixed
        << QStringLiteral("result:original");
}

void FolderUploadTest::pickerPreservesRealFiles() {
    QFETCH(QString, origin);
    QFETCH(QStringList, paths);
    QFETCH(QString, expected);
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QDir root(tmp.filePath("sample"));
    QVERIFY(root.mkpath("sub"));
    QVERIFY(root.mkpath("empty"));
    for (const auto &path : paths) {
        QFile file(root.filePath(path));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("ok"), 2);
    }

    Offline offline;
    QWebEngineProfile profile;
    profile.setUrlRequestInterceptor(&offline);
    QWebEngineView view;
    PickerPage page(&profile, false);
    page.directory = root.absolutePath();
    view.setPage(&page);
    view.resize(500, 250);
    view.show();
    view.activateWindow();
    view.setFocus();
    QSignalSpy loaded(&page, &QWebEnginePage::loadFinished);
    page.setHtml(QStringLiteral(R"HTML(
      <input id="pick" type="file" webkitdirectory style="width:480px;height:180px">
      <script>
        const pick = document.getElementById('pick');
        // Capture the browser's original selection before document-ready handlers.
        let original;
        window.addEventListener('input', e => { if (e.isTrusted) original = pick.files; }, true);
        pick.onchange = async e => {
          if (!original) return;
          if (location.origin !== 'https://drive.proton.me') {
            document.title = pick.files === original ? 'result:original' : 'result:changed';
            return;
          }
          const paths = await Promise.all(Array.from(pick.files, async file => {
            const text = await file.text().catch(() => 'unreadable');
            return file.webkitRelativePath + '=' + text;
          }));
          document.title = 'result:' + paths.sort().join('|');
        };
        requestAnimationFrame(() => requestAnimationFrame(() => document.title = 'ready'));
      </script>
    )HTML"), QUrl(origin));
    QTRY_VERIFY_WITH_TIMEOUT(!loaded.isEmpty(), 5000);
    QVERIFY(loaded.first().first().toBool());
    QTRY_COMPARE_WITH_TIMEOUT(page.title(), QStringLiteral("ready"), 5000);
    QVERIFY(view.focusProxy());
    if (paths == QStringList{"sub/nested.txt"}) {
        QTest::keyClick(view.focusProxy(), Qt::Key_Tab);
        QTest::keyClick(view.focusProxy(), Qt::Key_Space);
    } else {
        QTest::mouseClick(view.focusProxy(), Qt::LeftButton, Qt::NoModifier, QPoint(40, 25));
    }
    QTRY_VERIFY_WITH_TIMEOUT(page.title().startsWith("result:"), 5000);
    QCOMPARE(page.title(), expected);
}

QTEST_MAIN(FolderUploadTest)
#include "test_folder_upload.moc"
