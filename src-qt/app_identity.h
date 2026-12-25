// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <QString>

enum class AppEdition { Preview, Production };

struct AppIdentity {
    QString applicationName;
    QString displayName;
    QString desktopFileName;
    QString iconName;
    QString socketName;

    void apply() const;
};

AppIdentity appIdentity(AppEdition edition);
