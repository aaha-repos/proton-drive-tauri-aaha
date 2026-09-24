# Changelog

Last Updated: 2026-09-24

## v2.0.0 — 2026-09-24 (pre-release)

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
