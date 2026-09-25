# Changelog

Last Updated: 2026-09-24

## v2.0.1 — 2026-09-25

- Finished downloads now show a desktop notification ("Download complete",
  with the file name and a "Show in folder" button, or "Download failed").
  It is a local D-Bus call to the desktop's notification service; nothing is
  sent over the network.
- Download success is checked against the file actually written, working
  around a WebKitGTK backend quirk that reports every download after one
  failure as failed.
- The Release workflow now publishes as the latest release by default, with an
  optional `prerelease` input.

## v2.0.0 — 2026-09-24

- Promoted from pre-release on 2026-09-25 after private real-account
  acceptance on Fedora 44 KDE Plasma. Proton Docs and Sheets open in their
  own windows and autosave, fixing the Electron edition's loading loop, and
  Drive's "+ New" button no longer shows twice.


- Rebuilt Proton Drive (AAHA) on Tauri 2 and the system WebKitGTK engine,
  replacing the Electron edition (`proton-drive-aaha` v1.3.0) whose v1.4/v1.5
  candidates could not render Proton Docs/Sheets.
- HTTPS `proton.me` navigation policy with deceptive-suffix protection, external
  link hand-off, denial of non-web schemes, and unit tests.
- Proton Docs/Sheets popups open as related WebKit windows sharing the Drive
  session and opener, with the same policy applied to every window.
- Downloads to `~/Downloads` without overwriting; single-instance focus.
- No Tauri IPC exposed to remote content; no AAHA telemetry.
- Locked builds producing AppImage, RPM, and DEB with `SHA256SUMS`; CI
  validation and a manual-only release workflow.
