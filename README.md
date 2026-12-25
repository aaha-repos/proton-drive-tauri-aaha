<!-- SPDX-License-Identifier: Apache-2.0 -->
# AAHA Drive

Updated December 25, 2026

**Unofficial desktop app for [Proton Drive](https://drive.proton.me/).** Adam And His Agents (AAHA) builds the desktop wrapper for Fedora KDE Plasma. Proton AG runs the hosted service. AAHA is independent of Proton AG. The app opens the website in its own window and does not sync a local folder.

## Editions

| Edition | Status | Renderer | Package identity |
| --- | --- | --- | --- |
| Tauri v2.0.1 | [Published v2.0.1](https://github.com/aaha-repos/proton-drive-tauri-aaha/releases/tag/v2.0.1) | Fedora WebKitGTK | `proton-drive-aaha` |
| Qt v3.0.0 preview | Private owner test | Fedora Qt WebEngine (Chromium based) | `proton-drive-aaha-qt-preview` |
| Qt v3.0.0 | Check the [release record](https://github.com/aaha-repos/proton-drive-tauri-aaha/releases) before installing | Fedora Qt WebEngine (Chromium based) | `proton-drive-aaha` |

The Qt preview has separate executable, launcher and data identities. The Qt production RPM reuses Tauri's package name and launcher for DNF upgrades. It leaves Tauri's profile untouched. Tauri users sign in again on first launch.

## Qt preview

Preview 6 targets **Fedora 45 x86_64 KDE Plasma** with `qt6-qtbase-6.12.1-1.fc45` and `qt6-qtwebengine-6.140.1-1.fc45`, both in Fedora 45 stable updates. The app has a Qt-owned window around the official Drive, Docs and Sheets pages, one persistent Qt profile shared across its windows, guarded top-level navigation, single-instance focus, collision-safe downloads and local desktop notifications. Closing the last visible window asks for confirmation because Proton can prepare a transfer inside the page before Qt receives a browser download request. Browser push is disabled. Installed preview 3 testing confirmed that close confirmation during a provider transfer, along with core Drive, Docs and Sheets workflows. Preview 4's installed Docs PDF test still showed no print dialog because the provider used a frame-specific Qt print request. Installed preview 5 passed the Docs PDF, restart and physical file drag checks.

Build the preview RPM from the exact commit in a clean worktree.

```bash
tools/build-preview-rpm.sh <full-commit-sha>
```

The script writes an RPM, SRPM, `SHA256SUMS` and `source-revision.txt` under `dist/qt-preview/`. A digest-pinned Fedora 45 container is used when `rpmbuild` is unavailable locally. Set `AAHA_PREVIEW_USE_FEDORA_CONTAINER=1` to require that Fedora container even on a host with `rpmbuild`.

```bash
AAHA_PREVIEW_USE_FEDORA_CONTAINER=1 tools/build-preview-rpm.sh <full-commit-sha>
```

The preview includes the acceptance guide at `/usr/share/doc/proton-drive-aaha-qt-preview/docs/testing/fedora-qt-preview.md`. In the source tree, see `docs/testing/fedora-qt-preview.md` for checksum verification, installation and the full test sequence. The local preview RPM is **unsigned** and is not a managed release or a COPR package.

The Qt profile uses the XDG data and cache locations, normally `~/.local/share/aaha/proton-drive-qt/storage/` and `~/.cache/aaha/proton-drive-qt/cache/`. It is independent of the preview launcher name so an accepted production Qt package can use the same profile after every preview process has exited. Qt saves session cookies to disk for the requested restart persistence. Do not remove either edition's profile during validation.

## Uploading folders in Qt

Preview 6 and the Qt production package filter [synthetic dot entries](https://github.com/aaha-repos/proton-drive-tauri-aaha/issues/4) that caused failed transfers in Preview 5. Files such as `.keep.txt` stay in the selection. The folder picker can omit **empty directories** because the browser supplies only file paths. Check the destination after uploading and create any missing empty directories in Drive. Dragging a folder from Dolphin uses a separate path. See the [privacy notice](PRIVACY.md#folder-selections) for how the filter works.

## Qt production RPM

The Fedora 45 app appears in KDE as **AAHA Drive**, with a blue cloud folder and an amber tab. It keeps the `proton-drive-aaha` package name, executable and desktop file ID so DNF can upgrade the public Tauri v2.0.1 package while leaving Tauri's separate data directory intact. It conflicts with the Qt preview RPM. Close the preview, remove only its package, and retain its Qt profile before installing a verified production package. The two Qt editions use the same profile and single-instance socket. The [production qualification guide](docs/testing/fedora-qt-production.md) describes the required signed-artifact and managed-update checks.

Qt WebEngine contains Chromium code. The [Qt/Google boundary audit](docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md) and [privacy notice](PRIVACY.md) describe what is known and what still requires final-artifact validation. An anonymous test on this Fedora host observed failed Chromium IPv6 reachability probes to a Google Public DNS address. The Qt preview does not include Google Chrome or a separate Chrome updater. This is not a promise that no Google endpoint can be contacted in every web flow.

## Tauri v2.0.1

Tauri v2.0.1 uses the system WebKitGTK renderer and exposes no Tauri IPC to Proton pages. Its manual RPM, AppImage and DEB are available from its GitHub release. There is currently no managed DNF repository for that edition. On Fedora, install its downloaded RPM with DNF; `./build.sh` is the legacy Tauri three-format source build. The Tauri profile lives under `~/.local/share/com.adamandhisagents.protondrive/` and stays available during Qt testing.

For a downloaded Tauri RPM, run the following from its directory.

```bash
sudo dnf install ./proton-drive-aaha-[0-9]*.x86_64.rpm
```

Its in-app pages are Proton HTTPS origins; external web and mail links use the system handler. Docs and Sheets use related WebKit windows, and downloads use the desktop Downloads folder and local notifications. Fedora's WebKitGTK supplies the renderer; the Tauri edition does not bundle Chromium.

The Tauri edition replaced an earlier Electron wrapper. Its WebKitGTK choice avoided bundling Chromium in that edition; the Qt preview makes a different, disclosed renderer choice. Historical Tauri behavior and changes are in the source repository’s `CHANGELOG.md`.

## Release status

See [published releases](https://github.com/aaha-repos/proton-drive-tauri-aaha/releases) for the supported version and installation instructions. Tauri v2.0.1 was the latest public version on December 25, 2026. Local RPMs are unsigned and private. COPR builds can be publicly visible before promotion. Use a Qt build only after the maintainer publishes its signed RPM details, project key fingerprint and managed update instructions. See [repository verification](https://github.com/aaha-repos/proton-drive-tauri-aaha/issues/5).

## License and affiliation

AAHA wrapper code is Apache-2.0. The cloud-folder artwork (`/usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg`) is by Adam And His Agents under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The hosted Proton service and Fedora Qt dependencies have their own terms and licenses. The Qt production package installs its `NOTICE` and license texts under `/usr/share/licenses/proton-drive-aaha/`. See our [security policy](SECURITY.md) and [provider-rights review](docs/research/2026-12-08-proton-drive-qt-provider-rights.md).
