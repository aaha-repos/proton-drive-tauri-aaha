#include "single_instance.h"

#include <QCoreApplication>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstring>

class SingleInstanceTest : public QObject {
    Q_OBJECT

private slots:
    void secondLaunchActivatesFirst();
    void secondProcessActivatesFirst();
    void previewAndProductionShareTheLock();
    void abandonedSocketDoesNotBlockStartup();
};

void SingleInstanceTest::secondLaunchActivatesFirst() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString name = dir.filePath(QStringLiteral("aaha-proton-drive-qt"));
    SingleInstance first(name);
    QVERIFY(first.acquireOrActivate());
    QSignalSpy activations(&first, &SingleInstance::activationRequested);
    SingleInstance second(name);
    QVERIFY(!second.acquireOrActivate());
    QTRY_COMPARE(activations.count(), 1);
}

void SingleInstanceTest::secondProcessActivatesFirst() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString name = dir.filePath(QStringLiteral("aaha-proton-drive-qt"));
    SingleInstance first(name);
    QVERIFY(first.acquireOrActivate());
    QSignalSpy activations(&first, &SingleInstance::activationRequested);

    QProcess child;
    child.start(QCoreApplication::applicationDirPath() + QStringLiteral("/single_instance_probe"),
                {name});
    QVERIFY(child.waitForStarted(3000));
    QVERIFY(child.waitForFinished(3000));
    QCOMPARE(child.exitCode(), 0);
    QTRY_COMPARE(activations.count(), 1);
}

void SingleInstanceTest::previewAndProductionShareTheLock() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString name = dir.filePath(QStringLiteral("aaha-proton-drive-qt"));
    QCoreApplication::setApplicationName(QStringLiteral("proton-drive-aaha-qt-preview"));
    SingleInstance preview(name);
    QVERIFY(preview.acquireOrActivate());
    QCoreApplication::setApplicationName(QStringLiteral("proton-drive-aaha"));
    SingleInstance production(name);
    QVERIFY(!production.acquireOrActivate());
}

void SingleInstanceTest::abandonedSocketDoesNotBlockStartup() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString name = dir.filePath(QStringLiteral("aaha-proton-drive-qt"));
    const QByteArray nativeName = name.toLocal8Bit();
    struct sockaddr_un address {};
    address.sun_family = AF_UNIX;
    QVERIFY(nativeName.size() < static_cast<int>(sizeof(address.sun_path)));
    std::memcpy(address.sun_path, nativeName.constData(), nativeName.size() + 1);
    const int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    QVERIFY(fd >= 0);
    QCOMPARE(::bind(fd, reinterpret_cast<struct sockaddr *>(&address), sizeof(address)), 0);
    ::close(fd);

    SingleInstance recovered(name);
    QVERIFY(recovered.acquireOrActivate());
}

QTEST_GUILESS_MAIN(SingleInstanceTest)
#include "test_single_instance.moc"
