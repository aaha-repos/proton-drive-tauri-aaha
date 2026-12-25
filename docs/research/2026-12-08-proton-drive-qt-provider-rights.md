<!-- SPDX-License-Identifier: CC-BY-4.0 -->
# Proton Drive Qt wrapper: provider rights and release boundary

Initial review December 8, 2026. Updated December 25, 2026 for AAHA Drive, an unofficial AAHA Fedora KDE Qt WebEngine shell that loads Proton's hosted Drive, Docs, Sheets, and account pages. This design does not ship Proton source, the Drive SDK or CLI, or a separate Drive API client. These public sources establish release risks, not legal clearance or Proton endorsement.

## Linux product scope and web workflow

Proton currently lists Windows and macOS Drive desktop apps, a Linux-capable CLI, and the Drive web app; it does not list a Linux Drive GUI download. Its autumn/winter 2026 roadmap says an official Linux beta is in development and will *likely* start as a headless sync daemon. The AAHA product should therefore be described as a web-app wrapper, without a native sync or official-client claim. [Drive downloads](https://proton.me/drive/download); [Proton roadmap](https://proton.me/blog/2026-autumn-winter-roadmaps).

Proton documents browser workflows for files, uploads, downloads, Docs, and Sheets. Sheets creation opens a new tab at `docs.proton.me`; Docs and Sheets use that domain, while Drive and sign-in use `drive.proton.me` and `account.proton.me`. A successful Qt renderer probe does not establish that a packaged wrapper handles related windows, shared sessions, file operations, and editor persistence. Proton's browser recommendation page discusses **Mail**, so it is not a Drive-specific Qt WebEngine certification. [Drive web guide](https://proton.me/support/drive-web-guide); [Sheets creation](https://proton.me/support/sheets-create); [Docs and Sheets domain](https://proton.me/support/sheets-import-export); [sign-in guidance](https://proton.me/support/common-login-problems); [recommended browsers](https://proton.me/support/recommended-browsers).

## Hosted-service terms, branding, and icon

Proton's current Terms apply to account and service use. Section 2 restricts resale or sublicensing of the hosted service, abusive automation, and circumvention; it does not expressly address an ordinary, human-operated Qt browser shell. The wrapper must not imply that AAHA provides or resells Proton's service. [Proton Terms, §§1–2](https://proton.me/legal/terms).

Section 8 says the Terms do not grant rights to Proton trademarks without prior written permission. Proton's SDK README separately asks third-party apps to avoid Proton logos, trademarks, and design elements, distinguish themselves from official products, and disclose third-party status when prompting for account details. That README is evidence of Proton's stated integration expectations, but its SDK/API operating rules should not be presented as directly governing this pure hosted-web design. [Proton Terms, §8](https://proton.me/legal/terms); [Drive SDK README](https://github.com/ProtonDriveApps/sdk/blob/main/README.md).

The [legacy Tauri notice](https://github.com/aaha-repos/proton-drive-tauri-aaha/blob/38aa664de51396e19cd38dc4a9a93f70a4421f06/NOTICE) credits the original service icon to Proton. The Qt packages exclude that image. The [media kit](https://proton.me/media/kit) concerns accompanying media and offers no clear authorization to use an official logo as an independent launcher.

On December 21 the owner approved **AAHA Drive**, the description **Unofficial desktop app for Proton Drive**, and the original cloud-folder icon (`assets/qt/aaha-drive-folder.svg` in the source tree) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/legalcode.en). The artwork was drawn for Adam And His Agents with AI assistance using original vector paths. The icon has a blue folder, white cloud and amber tab. Its release form adds an accessible title, description and attribution to the approved artwork. Keep the attribution and indicate changes. The artwork license grants no trademark rights. The separate Fold organization mark is outside this RPM.

The descriptive reference tells users which service the wrapper opens. Retaining the technical identifier `proton-drive-aaha` permits a normal upgrade from Tauri. The installed `/usr/share/licenses/proton-drive-aaha/NOTICE` disclaims affiliation. AAHA's approval records its own design choice. No Proton authorization or sponsorship has been established.

## Folder picker compatibility

Preview 6 and production candidate 3.0.0-4 add an AAHA-authored [Qt application-world script](https://doc.qt.io/qtwebengine/qwebenginescript.html#ScriptWorldId-enum). It removes the [Qt folder marker](https://github.com/qt/qtwebengine/blob/v6.140.1/src/core/file_picker_controller.cpp#L154-L165) from the selected files before [Drive handles the change](https://github.com/ProtonMail/WebClients/blob/321ec53056fdbc409cdcb03358eb3f0ecf9df04e/applications/drive/src/app/legacy/hooks/drive/useUploadInput.ts#L34-L43). It uses the [HTML file input interface](https://html.spec.whatwg.org/multipage/input.html#dom-input-files). It neither copies Proton implementation code nor calls an upload API. The user still chooses the folder and Proton handles uploads. Review this behavior with the current provider terms and retire the filter when the upstream issue is resolved. See [privacy details](../../PRIVACY.md#folder-selections).

## Source and Qt redistribution boundary

The [Proton WebClients repository](https://github.com/ProtonMail/WebClients) states GPL-3.0-or-later for its code and data; the [Drive SDK](https://github.com/ProtonDriveApps/sdk/blob/main/README.md) is MIT and explicitly distinguishes its source license from rights to access Proton's hosted service. Loading Proton-hosted pages at runtime does not itself package those repositories in the AAHA RPM. Verify the actual build inputs and RPM payload contain no copied Proton client code, images, SDK, or CLI; any addition changes this analysis. The SDK README currently describes personal, noncommercial projects under guidelines and says third-party production SDK use is not ready. That status is **not** a blanket prohibition on the hosted-web shell, nor a public-release authorization for a future SDK client.

Qt WebEngine uses Chromium and has Qt-specific LGPLv3/GPLv2/GPLv3 or commercial licensing plus Chromium component licenses. Confirm the chosen Fedora Qt packages, RPM payload, source and notice obligations against the actual build before distribution. The wrapper's Apache-2.0 license covers its own code. Installed license texts are in `/usr/share/licenses/proton-drive-aaha/`. [Qt WebEngine licensing](https://doc.qt.io/qtwebengine/qtwebengine-licensing.html).

## Fedora package review

The original [September README and privacy notice](https://github.com/aaha-repos/proton-drive-tauri-aaha/tree/714330b6e3f1aac2562483773f3e063c588669db) predate the new documentation default. On December 21 the owner confirmed control of both files and their existing Apache-2.0 coverage. Their license identifiers record that scope. The new security policy, marked research and test guides, and cloud-folder artwork use CC BY 4.0.

The production build uses dynamically linked Fedora Qt libraries. Headers for Core, DBus, GUI, Network, Print Support, Widgets, WebEngine Core and WebEngine Widgets offer LGPLv3. Qt Test is used for tests. The production RPM installs the GPLv3 and LGPLv3 texts from Fedora's Qt base package together with a notice explaining shared library replacement and debugging. See [LGPLv3 sections 3 and 4](https://spdx.org/licenses/LGPL-3.0-only.html) and [Qt's licensing guidance](https://www.qt.io/development/open-source-lgpl-obligations). Fedora supplies the runtime and separately licensed Chromium components. Repeat the check if the dependency or linking model changes.

Fedora's license data lists [Apache-2.0](https://forge.fedoraproject.org/legal/fedora-license-data/src/commit/7d596349a19b469525b68f3522e8ff60d998af1b/data/Apache-2.0.toml) as allowed and [CC-BY-4.0](https://forge.fedoraproject.org/legal/fedora-license-data/src/commit/7d596349a19b469525b68f3522e8ff60d998af1b/data/CC-BY-4.0.toml) as allowed for content and documentation. AAHA uses the latter for the new icon and marked documents. The [COPR rules](https://docs.copr.fedorainfracloud.org/user_documentation.html#what-i-can-build-in-copr) apply to all uploaded material, including the source package. The Qt source archive deliberately excludes legacy client material and the build fetches no proprietary content.

## Remaining release evidence

- Confirm the provenance of all contributed materials and record the maintainer's rights and security review against the exact protected revision, package digests and intended channel.
- Verify the actual COPR output and signing key. Check license and notice files with optional documentation disabled. Recheck the installed desktop identity, network observations, profile retention, accessibility and managed DNF lifecycle on the signed build.
- Keep the signed candidate and release decision separate from private preview results. No account data belongs in this record.
