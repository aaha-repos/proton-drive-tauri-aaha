#pragma once

#include <QMainWindow>
#include <QWebEngineView>

class BrowserSession;
class DrivePage;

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

private:
    DriveView *view_;
    DrivePage *page_;
};
