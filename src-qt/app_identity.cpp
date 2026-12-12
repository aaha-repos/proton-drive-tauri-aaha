// SPDX-License-Identifier: Apache-2.0
#include "app_identity.h"

AppIdentity appIdentity(AppEdition edition) {
    const QString name = edition == AppEdition::Production
                             ? QStringLiteral("proton-drive-aaha")
                             : QStringLiteral("proton-drive-aaha-qt-preview");
    return {name, name, name, QStringLiteral("aaha-proton-drive-qt")};
}
