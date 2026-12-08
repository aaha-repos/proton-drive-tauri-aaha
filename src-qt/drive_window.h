#pragma once

#include <QMainWindow>
#include <QWebEngineView>

class BrowserSession;
class DrivePage;
class QCloseEvent;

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
    DriveView *view() const;
    DrivePage *page() const;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    BrowserSession *session_;
    bool popup_;
    DriveView *view_;
    DrivePage *page_;
};
