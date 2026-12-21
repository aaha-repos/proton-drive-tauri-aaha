<!-- SPDX-License-Identifier: CC-BY-4.0 -->
# Security policy for AAHA Drive

## Report a vulnerability privately

For a problem in the desktop wrapper, launcher or package, open [Security advisories](https://github.com/aaha-repos/proton-drive-tauri-aaha/security/advisories) and select **Report a vulnerability**. If that button is missing, use [Issues](https://github.com/aaha-repos/proton-drive-tauri-aaha/issues) only to request a private channel. Keep all vulnerability details private until a maintainer provides one.

Include the app and Fedora versions, installation source, likely impact and steps to reproduce with synthetic data. Omit account details, credentials, session files, private links, screenshots and network traces. AAHA will never need your password or recovery codes.

For a problem in Proton's hosted service, use [Proton's security reporting channel](https://proton.me/security/bug-bounty). If you are unsure where the issue belongs, report it privately to AAHA so we can help route it.

## Supported versions

| Period | Version receiving security fixes |
| --- | --- |
| Until the first stable Qt release | Tauri 2.0.1 |
| From the first stable Qt release onward | Latest stable Qt version |

Private previews and unsigned drafts do not replace a supported stable release. We welcome private reports about test builds.

## Who responds

The primary security maintainer is [adamnold](https://github.com/adamnold). The backups are [acsf-randersen](https://github.com/acsf-randersen) and [tb-emundt](https://github.com/tb-emundt). Use the private reporting route above for sensitive information.

We review dependency and upstream alerts weekly. We aim to acknowledge private reports within seven calendar days and prioritize suspected active exploitation immediately. We coordinate mitigation, verified updates and disclosure with the reporter. We will announce any change to support coverage.
