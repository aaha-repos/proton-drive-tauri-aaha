#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QTest>

class LaunchArgumentsTest : public QObject {
    Q_OBJECT

private slots:
    void webEngineArgumentsAreRejectedBeforeStartup();
};

void LaunchArgumentsTest::webEngineArgumentsAreRejectedBeforeStartup() {
    const QString appPath = qEnvironmentVariable("AAHA_TEST_APP");
    QVERIFY(!appPath.isEmpty());
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString runtime = dir.filePath(QStringLiteral("runtime"));
    QVERIFY(QDir().mkpath(runtime));
    QVERIFY(QFile::setPermissions(runtime, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("HOME"), dir.path());
    environment.insert(QStringLiteral("XDG_RUNTIME_DIR"), runtime);
    environment.insert(QStringLiteral("XDG_DATA_HOME"), dir.filePath(QStringLiteral("data")));
    environment.insert(QStringLiteral("XDG_CACHE_HOME"), dir.filePath(QStringLiteral("cache")));
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));

    QProcess child;
    child.setProcessEnvironment(environment);
    child.start(appPath, {QStringLiteral("--webEngineArgs"),
                             QStringLiteral("--remote-debugging-port=9224")});
    QVERIFY(child.waitForStarted(3000));
    const bool finished = child.waitForFinished(2500);
    if (!finished) {
        child.kill();
        child.waitForFinished(3000);
    }
    QVERIFY2(finished, "WebEngine command-line options reached a running browser");
    QCOMPARE(child.exitCode(), 2);
}

QTEST_GUILESS_MAIN(LaunchArgumentsTest)
#include "test_launch_arguments.moc"
