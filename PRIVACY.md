<!-- SPDX-License-Identifier: Apache-2.0 -->
# Privacy and network behavior

Last updated: 2026-12-21

This repository has a public Tauri v2.0.1 release and an unreleased Qt shell being tested under separate preview and draft production package identities. All load Proton's hosted Drive pages. Proton authentication, files, Docs, Sheets, sharing and provider/CDN requests remain part of using that service. AAHA adds no analytics, crash reporting, telemetry or update ping.

## Current Tauri v2.0.1 release

The Tauri edition uses Fedora's system WebKitGTK. It does not package Chromium, Google Chrome or a Google updater. Proton pages receive no Tauri IPC capabilities; `withGlobalTauri` is off. Its cookies, local storage and cache are separate from the Qt preview, normally under `~/.local/share/com.adamandhisagents.protondrive/`.

Those renderer facts apply to the Tauri edition only. They do not establish that every provider-controlled web page avoids third-party network requests.

## Unreleased Qt preview and production candidate

The Qt preview and draft production candidate use Fedora's Chromium-based Qt WebEngine. The current Fedora 45 test workstation has `qt6-qtbase-6.12.1-1.fc45.x86_64` and `qt6-qtwebengine-6.140.1-1.fc45.x86_64`. Qt WebEngine now has its [own version scheme](https://www.qt.io/blog/new-release-cadence-for-qt-webengine-and-qt-pdf); `6.140.1` is not a Qt framework version of 6.140. The Qt RPMs dynamically use Fedora Qt packages; they do not install Google Chrome or a separate Chrome updater. The wrapper explicitly disables browser push; [Qt documents](https://doc-snapshots.qt.io/qtwebengine/qwebengineprofile.html) that enabling it would route messages through Google Firebase Cloud Messaging. Site permission requests and JavaScript file-system access are denied by default. Proton pages have no AAHA JavaScript-to-native bridge. The wrapper discards page JavaScript console messages and source URLs instead of sending them to local logs.

The Qt profile uses explicit XDG paths, normally `~/.local/share/aaha/proton-drive-qt/storage/` and `~/.cache/aaha/proton-drive-qt/cache/`. It stores cookies, including session cookies, on disk to support the requested sign-in persistence across full restarts. The Qt shell does not read, copy or delete the Tauri profile. Downloads go to the user's Downloads folder; local desktop notices can display the downloaded filename, and “Show in folder” asks the desktop file manager to reveal it. External web and mail links go to the system handler.

### Google service and traffic audit

The [Fedora Qt WebEngine source/package review](docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md) covers the earlier 6.11.2 and 6.140.0 packages; it has not yet been repeated for 6.140.1. [Qt WebEngine 6.140.0 source](https://github.com/qt/qtwebengine/blob/v6.140.0/src/core/CMakeLists.txt) disables Safe Browsing, reporting, remoting and background mode; the exact compiled Fedora GN configuration has not been independently recovered. The installed 6.140.0 core library contained Google endpoint strings, but embedded strings alone do not show a network connection.

An earlier **anonymous, unsigned-in** process trace of a Qt WebEngine 6.11.2 preview classified only IPv4 destinations, all in a [Proton AG-announced prefix](https://stat.ripe.net/data/network-info/data.json?resource=185.70.42.40). Its text-marker scan could not identify a numeric Google IPv6 address. That historical check cannot support an absence-of-Google-attempts claim.

A 25-second **anonymous** run of the interim `-3.fc45` RPM on Fedora 45 with Qt base 6.12.1 and WebEngine 6.140.0 used an empty profile and software rendering. It stayed open and made five IPv4 connection calls to three addresses in [Proton AG's AS62371](https://stat.ripe.net/data/as-overview/data.json?resource=AS62371). It also made six UDP socket `connect` attempts to Google's `2001:4860:4860::8888` at port 443; all returned `ENETUNREACH` on this host. A network-syscall follow-up found no send call on those sockets. [Chromium source](https://chromium.googlesource.com/chromium/src/+/09ac7a7a3a4ac7c5c80ce7025ceeb45ba2a0f678/net/dns/host_resolver_manager.cc) identifies this address and port as its IPv6 reachability probe. These failed route checks show a Google-address code path, but no packet sent to Google in this observation. Qt's [default DNS mode](https://doc-snapshots.qt.io/qtwebengine/qwebengineglobalsettings.html) uses the system resolver.

The preview `-3.fc45` RPM was subsequently rebuilt and audited under exact SHA256 `d0b7224c3cf4b8061663a37a151a13d5813c226b4675d9986399b6a2d2f0394a`; its private handoff records that result. A later 30-second anonymous startup check of preview `-5.fc45`, SHA256 `45dbf30593775648d77c429b7a062d6afef3f4b20fc820c40c150ddf7dd24e59`, on WebEngine 6.140.1 observed five IPv4 connection calls to three Proton AG addresses and six Google Public DNS IPv6 route probes, all returning `ENETUNREACH`. Each production candidate must receive a separate anonymous audit bound to its exact RPM digest before any public release; the candidate-specific result belongs in the release record. These checks do not cover signed-in workflows, all protocols, longer idle time, other networks or every page path. **No zero-Google-traffic guarantee is made.**

## Maintenance boundary

Maintainers and agents must not read, export, capture or inspect Proton account data, document content, metadata, filenames, identifiers, full account URLs, live session state, caches or network payloads. Use public first-party material, wrapper source and binaries, and empty disposable profiles. The owner performs real-account testing privately and reports only sanitized pass/fail results. Do not include personal account traces, screenshots or logs in issues or pull requests.
