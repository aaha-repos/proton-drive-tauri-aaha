<!-- SPDX-License-Identifier: CC-BY-4.0 -->
# Fedora KDE production Qt package qualification

Status: draft release qualification. This document does not authorize publication.

Record the exact source revision, RPM/SRPM SHA256, Fedora release, Qt base and WebEngine package versions, and package signature before installation. Use a disposable Fedora 45 x86_64 system to verify DNF replacement of Tauri v2.0.1 by `proton-drive-aaha` v3.0.0, and confirm the old Tauri data directory remains untouched. Verify removal also leaves that directory and the Qt profile intact. The production RPM intentionally conflicts with the preview RPM, so close every preview process and remove only the preview package before installing production. Keep the Qt profile; both identities use it and the same single-instance socket.

On the owner's separate physical Fedora KDE Wayland host, install only a signed package from the approved managed repository after its key has been independently verified. Confirm the accepted preview profile opens in production without another sign-in. Repeat Drive, Docs, Sheets, uploads, downloads including last-window close confirmation, external links, restart persistence, keyboard and accessibility checks. Record sanitized pass/fail outcomes only; do not send account content, filenames, URLs, cookies, profile files, screenshots, logs or network traces.

Do not call the package released until the protected-ref build link, maintainer sign-off, security and rights reviews, COPR signature, repository trust, and managed DNF update have been verified.
