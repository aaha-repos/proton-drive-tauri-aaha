# Proton Drive for Linux — AAHA (Tauri edition)

Last Updated: 2026-09-24

Unofficial Proton Drive desktop app for Fedora KDE, built with
[Tauri 2](https://tauri.app/) by **Adam And His Agents (AAHA)**. It opens
Proton's official web app (`https://drive.proton.me`) in a dedicated window.

This replaces the Electron wrapper (`proton-drive-aaha`, last release v1.3.0).
The Electron v1.4/v1.5 candidates could not get Proton Docs/Sheets past their
loading screen inside Chromium/Electron; this edition uses the system WebKit
engine instead, which Proton supports through Safari.

> Not affiliated with Proton AG. See `NOTICE`.

## Why Tauri

- **No bundled Chromium.** The app is a few megabytes and uses Fedora's
  `webkit2gtk4.1`, which Fedora keeps patched through normal system updates.
- **No Google components.** There is no Chromium updater, Safe Browsing, or
  other Google background service to disable.
- **No bridge from the web page to your system.** Proton's pages get no Tauri
  IPC access (no capabilities are granted, `withGlobalTauri` is off).

## Fedora requirements

Running a prebuilt RPM or AppImage only needs WebKitGTK, which KDE and GNOME
installs normally already have:

```bash
sudo dnf install webkit2gtk4.1
```

Building from source additionally needs Rust (via `rustup`), Node.js, and:

```bash
sudo dnf install webkit2gtk4.1-devel openssl-devel curl wget file \
  libappindicator-gtk3-devel librsvg2-devel libxdo-devel rpm-build
sudo dnf group install "c-development"
```

## Install

If the Electron edition is installed, remove it first so the two launchers do
not share a taskbar identity (your old profile is kept):

```bash
cd proton-drive-aaha && ./uninstall.sh
```

Prefer the RPM from the latest release on Fedora:

```bash
sudo dnf install ./proton-drive-aaha-*.x86_64.rpm   # installs /usr/bin/proton-drive-aaha
```

Or run the AppImage directly from any location. To remove the RPM:
`sudo dnf remove proton-drive-aaha`.

## Build

```bash
./build.sh     # locked build; writes AppImage, RPM, DEB, and SHA256SUMS to dist/
```

## Behaviour

| Area | Behaviour |
| --- | --- |
| In-app pages | HTTPS `proton.me` and subdomains only (Drive, Docs, Sheets, Account). |
| Other links | Opened in your default browser; `mailto:` in your mail app. |
| Blocked | `file:`, `javascript:`, and other non-web schemes. |
| Docs/Sheets | Open as related windows that share Drive's session and opener. |
| Downloads | Saved to `~/Downloads`, never overwriting existing files. A local desktop notification reports each finished download, with a "Show in folder" button. |
| Uploads | Native GTK file chooser and drag-and-drop. |
| Single instance | Launching again focuses the existing window. |

Profile data (cookies, local storage, caches) lives under
`~/.local/share/com.adamandhisagents.protondrive/`. Delete that folder to sign
out completely and clear local data; it does not affect your Proton account or
cloud files.

## Differences from the Electron edition

- Hostname-level request blocking (Electron's `webRequest`) is not available
  in WebKitGTK through Tauri. It is also less relevant here because WebKitGTK
  has no Google update or telemetry services to block. Proton's own traffic is
  unchanged.
- The Electron profile at `~/.config/Proton Drive` is not migrated; sign in
  again once. Once the Electron edition is uninstalled, remove its old profile with
  `rm -rf ~/.config/"Proton Drive"` when you no longer need it.

## Status

`v2.0.0` passed the owner's private real-account acceptance on 2026-09-25 on
Fedora 44 KDE Plasma (Drive browsing, Proton Docs and Sheets opening in their
own windows with edits autosaving, and new documents created) and is the
current release. The Electron edition (`proton-drive-aaha`) is retired.

## License

Apache-2.0. See `LICENSE` and `NOTICE`.
