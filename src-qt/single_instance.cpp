#include "single_instance.h"

#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>

#include <utility>

SingleInstance::SingleInstance(QString socketName, QObject *parent)
    : QObject(parent),
      socketName_(std::move(socketName)),
      server_(std::make_unique<QLocalServer>()),
      lock_(std::make_unique<QLockFile>(socketName_ + QStringLiteral(".lock"))) {
    server_->setSocketOptions(QLocalServer::UserAccessOption);
    connect(server_.get(), &QLocalServer::newConnection, this, [this] {
        while (auto *connection = server_->nextPendingConnection()) {
            emit activationRequested();
            connection->disconnectFromServer();
            connection->deleteLater();
        }
    });
}

SingleInstance::~SingleInstance() {
    server_->close();
    server_.reset();
    lock_.reset();
}

bool SingleInstance::acquireOrActivate() {
    if (server_->isListening()) {
        return true;
    }
    if (!lock_->tryLock(200)) {
        for (int attempt = 0; attempt < 10; ++attempt) {
            QLocalSocket peer;
            peer.connectToServer(socketName_);
            if (peer.waitForConnected(100)) {
                peer.disconnectFromServer();
                return false;
            }
        }
        return false;
    }

    if (server_->listen(socketName_)) {
        return true;
    }

    QLocalSocket probe;
    probe.connectToServer(socketName_);
    if (probe.waitForConnected(100)) {
        lock_->unlock();
        return false;
    }
    if (QLocalServer::removeServer(socketName_) && server_->listen(socketName_)) {
        return true;
    }
    lock_->unlock();
    return false;
}
