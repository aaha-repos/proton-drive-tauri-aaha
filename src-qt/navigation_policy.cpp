#include "navigation_policy.h"

#include <QString>

NavigationDecision classifyTopLevel(const QUrl &url, bool popupBootstrap) {
    if (!url.isValid()) {
        return NavigationDecision::Deny;
    }

    const QString scheme = url.scheme().toLower();
    if (scheme == QStringLiteral("about")) {
        return popupBootstrap && url == QUrl(QStringLiteral("about:blank"))
                   ? NavigationDecision::Internal
                   : NavigationDecision::Deny;
    }
    if (scheme == QStringLiteral("https")) {
        QString host = url.host().toLower();
        if (host.endsWith(QLatin1Char('.'))) {
            host.chop(1);
        }
        if (host == QStringLiteral("proton.me") || host.endsWith(QStringLiteral(".proton.me"))) {
            return NavigationDecision::Internal;
        }
        return NavigationDecision::External;
    }
    if (scheme == QStringLiteral("http") || scheme == QStringLiteral("mailto")) {
        return NavigationDecision::External;
    }
    return NavigationDecision::Deny;
}
