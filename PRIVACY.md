<!-- SPDX-License-Identifier: Apache-2.0 -->
# Privacy and network behavior

Last updated on December 25, 2026

AAHA Drive opens Proton's hosted Drive pages. Proton handles authentication, files, Docs, Sheets and sharing. The pages can contact Proton's content delivery network and other providers. AAHA adds no analytics, crash reporting, telemetry or update ping.

The Tauri 2.0.1 and Qt 3.0.0 editions both use the RPM name `proton-drive-aaha`. The private Qt preview uses `proton-drive-aaha-qt-preview`. Check the installed version with `rpm -q proton-drive-aaha` and see [releases](https://github.com/aaha-repos/proton-drive-tauri-aaha/releases) for publication status.

## Tauri 2.0.1

The Tauri edition uses Fedora's system WebKitGTK. It does not package Chromium, Google Chrome or a Google updater. Proton pages receive no Tauri IPC capabilities. The `withGlobalTauri` setting is off. Tauri keeps its cookies, local storage and cache separate from both Qt editions, normally under `~/.local/share/com.adamandhisagents.protondrive/`.

Those renderer facts apply to the Tauri edition only. They do not establish that every provider-controlled web page avoids third-party network requests.

## Qt 3.0.0 and private Qt previews

Both Qt editions use Fedora's Chromium-based Qt WebEngine through shared libraries. They install neither Google Chrome nor a separate Chrome updater. The December 25 review used Fedora 45 with `qt6-qtbase-6.12.1-1.fc45.x86_64` and `qt6-qtwebengine-6.140.1-1.fc45.x86_64`. Qt WebEngine has its [own version scheme](https://www.qt.io/blog/new-release-cadence-for-qt-webengine-and-qt-pdf).

The wrapper disables browser push, which would otherwise route messages through [Google Firebase Cloud Messaging](https://doc.qt.io/qtwebengine/qwebengineprofile.html#setPushServiceEnabled). It denies site permission requests and JavaScript file-system access by default. Proton pages have no AAHA JavaScript-to-native bridge. The wrapper discards page JavaScript console messages and source URLs instead of sending them to local logs.

The Qt preview and production editions share a profile, normally under `~/.local/share/aaha/proton-drive-qt/storage/` and `~/.cache/aaha/proton-drive-qt/cache/`. They store cookies, including session cookies, on disk so you can stay signed in across restarts. Neither Qt edition reads, copies or deletes the Tauri profile. Downloads go to your Downloads folder. Local desktop notices can display the downloaded filename, and “Show in folder” asks your file manager to reveal it. External web and mail links go to the system handler.

### Folder selections

When you choose a folder, [Qt WebEngine's picker](https://github.com/qt/qtwebengine/blob/v6.140.1/src/core/file_picker_controller.cpp) can add a synthetic `.` entry for each subfolder. Proton Drive can report that entry as a [failed transfer](https://github.com/aaha-repos/proton-drive-tauri-aaha/issues/4).

Qt 3.0.0-4 and preview 6 introduce a folder filter that runs in [Qt's isolated application world](https://doc.qt.io/qtwebengine/qwebenginescript.html#ScriptWorldId-enum). It acts only on folder selections the browser marks as trusted in the top-level page at `https://drive.proton.me`. It checks names and relative paths locally. It removes an entry from the page's selection only when `File.name` is exactly `.` and `webkitRelativePath` ends in `/.`. Ordinary dotfiles remain in the selection.

**The filter does not recreate empty folders.** Check the destination and create any missing empty folders there.

The filter does not read file contents, log or transmit data, or pass the selection to native AAHA code. The page can see the resulting selection and handles the upload. The filter leaves local files and folders unchanged.

### Google service and traffic audit

The [Fedora Qt WebEngine review](docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md) covers 6.11.2, 6.140.0 and 6.140.1. The [6.140.1 build source](https://github.com/qt/qtwebengine/blob/v6.140.1/src/core/CMakeLists.txt) disables Safe Browsing, reporting, remoting and background mode. We have not independently recovered Fedora's exact generated build settings. The installed 6.140.0 and 6.140.1 core libraries contain Google endpoint strings. Those strings alone do not show a network connection.

An earlier **anonymous, unsigned-in** process trace of a Qt WebEngine 6.11.2 preview classified only IPv4 destinations, all in a [Proton AG-announced prefix](https://stat.ripe.net/data/network-info/data.json?resource=185.70.42.40). Its text-marker scan could not identify a numeric Google IPv6 address. That historical check cannot support an absence-of-Google-attempts claim.

A 25-second **anonymous** run of the interim `-3.fc45` RPM on Fedora 45 with Qt base 6.12.1 and WebEngine 6.140.0 used an empty profile and software rendering. It stayed open and made five IPv4 connection calls to three addresses in [Proton AG's AS62371](https://stat.ripe.net/data/as-overview/data.json?resource=AS62371). It also made six UDP socket `connect` attempts to Google's `2001:4860:4860::8888` at port 443; all returned `ENETUNREACH` on this host. A network-syscall follow-up found no send call on those sockets. [Chromium source](https://chromium.googlesource.com/chromium/src/+/09ac7a7a3a4ac7c5c80ce7025ceeb45ba2a0f678/net/dns/host_resolver_manager.cc) identifies this address and port as its IPv6 reachability probe. These failed route checks show a Google-address code path, but no packet sent to Google in this observation. Qt's [default DNS mode](https://doc-snapshots.qt.io/qtwebengine/qwebengineglobalsettings.html) uses the system resolver.

The preview `-3.fc45` RPM was subsequently rebuilt and audited under exact SHA256 `d0b7224c3cf4b8061663a37a151a13d5813c226b4675d9986399b6a2d2f0394a`; its private handoff records that result. A later 30-second anonymous startup check of preview `-5.fc45`, SHA256 `45dbf30593775648d77c429b7a062d6afef3f4b20fc820c40c150ddf7dd24e59`, on WebEngine 6.140.1 observed five IPv4 connection calls to three Proton AG addresses and six Google Public DNS IPv6 route probes, all returning `ENETUNREACH`. Each production candidate must receive a separate anonymous audit bound to its exact RPM digest before any public release; the candidate-specific result belongs in the release record. These checks do not cover signed-in workflows, all protocols, longer idle time, other networks or every page path. **No zero-Google-traffic guarantee is made.**

## Maintenance boundary

Maintainers and agents must not read, export, capture or inspect Proton account data, document content, metadata, filenames, identifiers, full account URLs, live session state, caches or network payloads. Use public first-party material, wrapper source and binaries, and empty disposable profiles. The owner performs real-account testing privately and reports only sanitized pass/fail results. Do not include personal account traces, screenshots or logs in issues or pull requests.
