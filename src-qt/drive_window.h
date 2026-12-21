#pragma once

#include <QMainWindow>
#include <QWebEngineView>

#include <atomic>
#include <memory>

class BrowserSession;
class DrivePage;
class QCloseEvent;
class QWebEngineFrame;

class DriveView : public QWebEngineView {
public:
    explicit DriveView(BrowserSession *session, QWidget *parent = nullptr);

protected:
    QWebEngineView *createWindow(QWebEnginePage::WebWindowType type) override;

private:
    BrowserSession *session_;
};

class DriveWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit DriveWindow(BrowserSession *session, bool popup, QWidget *parent = nullptr);
    ~DriveWindow() override;
    DriveView *view() const;
    DrivePage *page() const;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void printPage();
    void saveFramePdf(QWebEngineFrame frame);

    BrowserSession *session_;
    DriveView *view_;
    DrivePage *page_;
    bool printing_ = false;
    bool framePdfPending_ = false;
    std::shared_ptr<std::atomic_bool> alive_ = std::make_shared<std::atomic_bool>(true);
};
