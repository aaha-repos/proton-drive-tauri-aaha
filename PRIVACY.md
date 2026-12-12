# Privacy and network behavior

Last updated: 2026-12-11

This repository has two distinct desktop editions: the public Tauri v2.0.1 release and an unreleased Qt preview. Both load Proton's hosted Drive pages. Proton authentication, files, Docs, Sheets, sharing and provider/CDN requests remain part of using that service. AAHA adds no analytics, crash reporting, telemetry or update ping.

## Current Tauri v2.0.1 release

The Tauri edition uses Fedora's system WebKitGTK. It does not package Chromium, Google Chrome or a Google updater. Proton pages receive no Tauri IPC capabilities; `withGlobalTauri` is off. Its cookies, local storage and cache are separate from the Qt preview, normally under `~/.local/share/com.adamandhisagents.protondrive/`.

Those renderer facts apply to the Tauri edition only. They do not establish that every provider-controlled web page avoids third-party network requests.

## Unreleased Qt preview

The Qt preview uses Fedora's Chromium-based Qt WebEngine. The current build workstation has `qt6-qtbase-6.12.1-1.fc45.x86_64` and `qt6-qtwebengine-6.140.0-2.fc45.x86_64`. Qt WebEngine now has its [own version scheme](https://www.qt.io/blog/new-release-cadence-for-qt-webengine-and-qt-pdf); `6.140.0` is not a Qt framework version of 6.140. The preview RPM dynamically uses Fedora Qt packages; it does not install Google Chrome or a separate Chrome updater. The wrapper explicitly disables browser push; [Qt documents](https://doc-snapshots.qt.io/qtwebengine/qwebengineprofile.html) that enabling it would route messages through Google Firebase Cloud Messaging. Site permission requests and JavaScript file-system access are denied by default. Proton pages have no AAHA JavaScript-to-native bridge. The wrapper discards page JavaScript console messages and source URLs instead of sending them to local logs.

The Qt profile uses explicit XDG paths, normally `~/.local/share/aaha/proton-drive-qt/storage/` and `~/.cache/aaha/proton-drive-qt/cache/`. It stores cookies, including session cookies, on disk to support the requested sign-in persistence across full restarts. The preview does not read, copy or delete the Tauri profile. Downloads go to the user's Downloads folder; local desktop notices can display the downloaded filename, and “Show in folder” asks the desktop file manager to reveal it. External web and mail links go to the system handler.

### Google service and traffic audit

The [Fedora Qt WebEngine source/package review](docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md) distinguishes the earlier 6.11.2 package from the current 6.140.0 package. [Qt WebEngine 6.140.0 source](https://github.com/qt/qtwebengine/blob/v6.140.0/src/core/CMakeLists.txt) disables Safe Browsing, reporting, remoting and background mode; the exact compiled Fedora GN configuration has not been independently recovered. The installed 6.140.0 core library contains Google endpoint strings, but embedded strings alone do not show a network connection.

An earlier **anonymous, unsigned-in** process trace of the exact local preview RPM built from `c40f466` ran for 15 seconds with a disposable profile on Fedora 45 x86_64 and Qt WebEngine 6.11.2. It observed five IPv4 connection attempts to three addresses in a [Proton AG-announced prefix](https://stat.ripe.net/data/network-info/data.json?resource=185.70.42.40), attributed to [Proton AG's AS62371](https://stat.ripe.net/data/as-overview/data.json?resource=AS62371). A separate 12-second network-syscall scan found no Google, Gstatic or Firebase text marker. No Google-associated destination was identified in those observed startup/page windows. These findings are historical and do not establish traffic behavior for a preview built against WebEngine 6.140.0.

**Current candidate audit: pending.** The exact RPM built for Fedora 45's updated Qt packages needs a new anonymous, disposable-profile destination check. The audit will cover startup and the public Drive page, not signed-in workflows, all possible protocols, longer idle time or every page path. Only sanitized aggregate observations will be retained. **No zero-Google-traffic guarantee is made.**

## Maintenance boundary

Maintainers and agents must not read, export, capture or inspect Proton account data, document content, metadata, filenames, identifiers, full account URLs, live session state, caches or network payloads. Use public first-party material, wrapper source and binaries, and empty disposable profiles. The owner performs real-account testing privately and reports only sanitized pass/fail results. Do not include personal account traces, screenshots or logs in issues or pull requests.
