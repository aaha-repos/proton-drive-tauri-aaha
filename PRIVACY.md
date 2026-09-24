# Privacy and Network Behaviour

Last Updated: 2026-09-24

- No AAHA analytics, crash reporting, telemetry, or update checks are included.
- The app uses the system WebKitGTK engine. Unlike Chromium/Electron, it has no
  Google component updater, Safe Browsing, translation, or optimisation
  services.
- Proton Drive, Proton authentication, encrypted file transfer, Docs/Sheets,
  sharing, and Proton's CDNs remain required and are contacted as in a normal
  browser.
- Proton's pages cannot call into the app or your system: no Tauri IPC
  capabilities are granted to remote content.
- Non-Proton links leave the app and open in your default browser.
- Local profile data (sessions, cookies, local storage, caches) is stored under
  `~/.local/share/com.adamandhisagents.protondrive/`. Deleting it signs you out
  and clears local data only.

## Maintenance boundary

Maintainers and agents must never read, list, export, capture, or inspect any
Proton account data, content, metadata, filenames, identifiers, URLs, live
profile or session state, caches, logs, screenshots, or network payloads. Only
public first-party material, wrapper source and binaries, and empty disposable
profiles may be used. Real-account testing is done privately by the owner and
reported only as pass/fail.
