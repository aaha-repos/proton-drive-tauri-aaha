# Changelog

Updated December 25, 2026

## Unreleased — Qt preview and production candidate

- Preview 6 and production candidate 3.0.0-4 filter the synthetic `.`
  items added by Qt WebEngine when choosing a folder in Drive. Ordinary
  dotfiles and nested paths remain intact in offline tests. Empty
  directories can still be omitted. Installed qualification is pending.
- The second production draft uses AAHA Drive and its original cloud-folder
  icon. Its RPM preserves the package name and includes the Qt license
  texts and attribution even when optional documentation is skipped.
- Rebased the draft production candidate onto preview 5's frame-originated
  Docs PDF handler and pinned its Fedora 45 build to Qt base 6.12.1 and
  WebEngine 6.140.1. The public version remains unchanged.
- Installed preview 5 handles the frame-originated Docs PDF request with a
  native KDE save dialog. A saved PDF contained the expected synthetic text,
  and saved Docs and Sheets content survived a full process restart.
- In Preview 5, nested folder upload reported a failed synthetic `.` transfer item
  even though the real folder and files arrive. Physical file drag passed.
- Preview 4 used Fedora 45 WebEngine 6.140.1 and added a main-frame native
  print handler, but its installed Docs PDF test still showed no print dialog.
  The provider's request arrived through Qt's separate frame-print signal;
  preview 4 remains a failed qualification artifact.
- Installed preview 3 testing confirmed the last-window transfer warning,
  signed-in session retention across restart and reinstall, and core Drive,
  Docs and Sheets workflows. PDF export exposed the missing native print path.
- Prepared a draft production Qt package under the existing
  `proton-drive-aaha` RPM/launcher identity, with a package conflict against
  the private preview and the same Qt profile path. Public cutover remains
  gated by exact-artifact acceptance, rights, security and COPR checks.
- Rebuilt the private preview for Fedora 45's Qt base 6.12.1 and separately
  versioned Qt WebEngine 6.140.0 packages. Rechecked the source and privacy
  boundary for this earlier pair, including failed Chromium IPv6 route probes
  to a Google Public DNS address.
- Added a separate Qt Widgets and Qt WebEngine preview for Fedora 45 x86_64.
  It has its own launcher and RPM identity, an original AAHA icon and a
  persistent Qt profile separate from the current Tauri release.
- Added guarded Proton navigation and related popup windows, explicit
  default-deny permissions, single-instance focus and collision-safe downloads
  with local desktop notices.
- Prevented web-page console messages from entering local logs.
- After the owner's Fedora 45 test found that a large Proton transfer could
  still be in the provider page before Qt saw a browser download request, the
  preview now asks before closing the last visible window even at that stage.
- Added exact-revision Fedora RPM build and verification scripts. The local
  preview artifact is unsigned and awaits the owner's physical KDE acceptance;
  it has not been published as a release or COPR package.
- Documented the Chromium/Google service boundary and an initial anonymous
  network observation. The final artifact and signed-in workflows remain to be
  validated before a public Qt release.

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
