#pragma once

#include <QObject>
#include <QString>

#include <memory>

class QLocalServer;
class QLockFile;

class SingleInstance : public QObject {
    Q_OBJECT

public:
    explicit SingleInstance(QString socketName, QObject *parent = nullptr);
    ~SingleInstance() override;
    bool acquireOrActivate();

signals:
    void activationRequested();

private:
    QString socketName_;
    std::unique_ptr<QLocalServer> server_;
    std::unique_ptr<QLockFile> lock_;
};
