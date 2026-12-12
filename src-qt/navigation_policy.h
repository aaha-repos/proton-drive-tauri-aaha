#pragma once

#include <QUrl>

enum class NavigationDecision { Internal, External, Deny };

NavigationDecision classifyTopLevel(const QUrl &url, bool popupBootstrap = false);
