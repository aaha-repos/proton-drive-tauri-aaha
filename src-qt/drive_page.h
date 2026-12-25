#pragma once

#include <QWebEnginePage>

class QWebEngineProfile;

class DrivePage : public QWebEnginePage {
    Q_OBJECT

public:
    explicit DrivePage(QWebEngineProfile *profile, bool popupBootstrap, QObject *parent = nullptr);

signals:
    void topLevelNavigationRejected();

protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override;
    void javaScriptConsoleMessage(JavaScriptConsoleMessageLevel level, const QString &message,
                                  int lineNumber, const QString &sourceID) override;

private:
    bool allowBlankBootstrap_;
};
