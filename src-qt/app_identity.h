// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <QString>

enum class AppEdition { Preview, Production };

struct AppIdentity {
    QString applicationName;
    QString desktopFileName;
    QString iconName;
    QString socketName;
};

AppIdentity appIdentity(AppEdition edition);
