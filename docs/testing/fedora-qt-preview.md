<!-- SPDX-License-Identifier: CC-BY-4.0 -->
# Fedora KDE private acceptance: Proton Drive Qt preview

Status: owner-only test of an **unsigned, unreleased** local RPM. The existing Tauri v2.0.1 release and its profile remain available. This guide records results for the exact RPM that the owner installs; the earlier Qt Simple Browser pass does not substitute for it.

## 1. Receive the exact artifact

Copy the preview RPM and its supplied SHA256 value from the Codex workspace to the separate Fedora KDE workstation through a transfer method you control. Keep the RPM private. The build directory also contains an SRPM, `SHA256SUMS` and `source-revision.txt`; the owner needs the binary RPM and its matching revision/digest for this test.

Use the full filename supplied with the updated candidate, `proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm`. Keep the verified Preview 5 RPM and its own checksum available for rollback. Preview 6 requires a new digest. Wait for its exact SHA256 and Git revision before installation.

## 2. Record the workstation and verify the file

In a terminal on the separate workstation, from the directory containing the RPM:

```bash
cat /etc/fedora-release
uname -m
printf '%s\n' "$XDG_SESSION_TYPE"
rpm -q qt6-qtbase qt6-qtwebengine
sha256sum ./proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm
```

For this qualification, expect Fedora 45, `x86_64`, a KDE Plasma **Wayland** session, `qt6-qtbase-6.12.1-1.fc45.x86_64`, and `qt6-qtwebengine-6.140.1-1.fc45.x86_64`. Fedora lists [Qt base](https://packages.fedoraproject.org/pkgs/qt6-qtbase/qt6-qtbase/fedora-45-updates.html) and [Qt WebEngine](https://packages.fedoraproject.org/pkgs/qt6-qtwebengine/qt6-qtwebengine/fedora-45-updates.html) in Fedora 45 stable updates. Qt WebEngine 6.140.1 uses a [separate version scheme](https://www.qt.io/blog/qt-webengine-will-release-separate); it is not the Qt framework version. Compare the entire 64-character SHA256 value with the value supplied for the exact RPM. Stop if it differs. Record the Git revision supplied with the artifact.

Inspect its package identity and file paths:

```bash
rpm -qip ./proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm
rpm -qlp ./proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm
```

The name must be `proton-drive-aaha-qt-preview`; its executable, desktop entry and icon must carry the preview suffix. It must not own the Tauri `proton-drive-aaha` executable or desktop entry.

## 3. Install the private preview

Close all preview windows and confirm the process has exited. After the digest matches, upgrade the installed preview with the **unsigned private test RPM**.

```bash
sudo dnf --nogpgcheck upgrade ./proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm
rpm -q proton-drive-aaha-qt-preview
```

The `--nogpgcheck` allowance is only for this checksum-identified private test. A public release requires a trusted signed RPM and repository. The upgrade must retain the existing Qt profile and sign-in; do not remove or copy its data. If no preview is installed, use `sudo dnf --nogpgcheck install ./proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm` instead.

## 4. Open and test the app

Launch **Proton Drive (AAHA Qt Preview)** from the KDE application menu, or run `proton-drive-aaha-qt-preview`. Verify the existing preview profile remains signed in after the upgrade; if this is the first Qt launch, sign in manually and choose Proton's keep-signed-in option if offered. Do not copy cookies or profile data from Tauri or Qt Simple Browser.

Record only **pass**, **fail**, or **not offered** for each check, plus a short sanitized failure stage or visible message if needed:

1. Drive opens and renders; navigation and sign-in complete.
2. Existing files and folders browse normally; a file preview opens.
3. Create a Doc; edit, save, close and reopen it. Open an existing Doc and repeat.
4. Create a Sheet in its related window; edit, save, close and reopen it. Open an existing Sheet and repeat.
5. Docs and Sheets windows open and close without blank leftovers; the editor works across window handoff.
6. Upload an individual file through the picker and drag a file from Dolphin. Test [nested folders #4](https://github.com/aaha-repos/proton-drive-tauri-aaha/issues/4) separately.
   - Use **Upload folder** on a synthetic folder containing `root.txt`, `Nested/nested.txt`, `.keep.txt` and an empty subfolder called `Empty`. Drag a second copy with a different folder name from Dolphin as a whole folder.
   - For each method, verify the top-level folder name, relative paths, contents of all three files and presence of the empty folder. Check for failed transfers, including any extra `.` item. Record omissions and failures separately.
   - The offline picker test covers Qt's file list. It cannot confirm what reaches Drive. Qt WebEngine 6.140.1 omits empty folder names from the picker, so filtering the synthetic dot entries cannot restore them. Keep any missing folder or transfer failure open for resolution or a documented owner decision.
7. Copy and paste within Docs and Sheets, and try a normal clipboard interaction between the app and desktop.
8. Download a document, an image and any format you commonly use. Repeat a download with the same suggested filename; confirm neither file is overwritten. Check completion/failure notices and **Show in folder**. During a large file transfer, while Proton's own progress indicator is visible and before a KDE completion notice, attempt to close the last preview window: a confirmation should appear. Answer **No** and confirm the window stays open and the transfer can finish. Afterward, answer **Yes** to a normal exit confirmation. A failure notice is only expected when Qt has already received a browser download request; Proton's earlier in-page stage is not directly observable by the wrapper. [Proton's FileSaver design](https://github.com/ProtonMail/WebClients/blob/745643b8455c220b65c89860645c433435bf3357/applications/drive/src/app/modules/fileSaver/README.md) documents this staging, without establishing which mechanism your session used.
9. In Proton Docs, use **Download > PDF**. Proton's guidance may call the next step a print dialog; this preview should open a native PDF save dialog. Choose a destination, save the file, and confirm the PDF opens. Preview 4 failed at the missing-dialog step, so report that stage explicitly if it recurs. Other document exports should still work.
10. Open a non-Proton help or external link; confirm it opens in the system browser or mail client, rather than replacing the Drive page.
11. Launch the preview a second time while it is open; confirm the existing window is focused.
12. Work through core controls with keyboard only. Check visible focus, larger fonts, alternate colors and screen-reader information for AAHA-owned controls. Record provider-page limitations separately.

Use test data you control. The Google/Chromium destination audit is performed anonymously by the maintainers; no network capture is requested on your signed-in workstation. Do not send account identifiers, document contents, personal filenames, full URLs, screenshots, logs, cookies, profile contents or network traces to AAHA or Codex. The RPM filename and SHA256 in the result form identify the test artifact and are safe to report.

## 5. Check a full restart and package lifecycle

Close **all** Qt preview windows and confirm in KDE System Monitor that no preview process remains. Launch it again. Record whether sign-in persists and whether the Doc and Sheet edits are present. The preview and a future production Qt package must not access the same Qt profile concurrently; their shared single-instance name enforces that boundary.

Close all preview windows again and confirm no preview process remains. Then test removal and retained data:

```bash
sudo dnf remove proton-drive-aaha-qt-preview
```

Check that the current Tauri app, if installed, still opens and that its sign-in is unaffected. If no Tauri app is installed, mark that part **not applicable**. Leave both profiles in place. For a profile-retention check, reinstall the **same verified RPM** with `sudo dnf --nogpgcheck install ./proton-drive-aaha-qt-preview-3.0.0~preview-6.fc45.x86_64.rpm`, then reopen the preview and record whether its session and edits persist. Do not delete either profile during this validation.

## 6. Send the sanitized result

```text
Date / Fedora release / architecture / session type:
Qt base / Qt WebEngine package versions:
Preview Git revision / RPM filename / SHA256:
Installed package identity:
Drive render / sign-in / browsing / preview:
Docs new and existing, edit / save / reopen:
Sheets new and existing, edit / save / reopen:
Related-window behavior:
File picker / individual file drag / clipboard:
Folder picker — root / nested / dotfile / empty folder / failed transfers:
Whole-folder drag — root / nested / dotfile / empty folder / failed transfers:
Downloads / repeat-name protection / notices / Show in folder:
Docs PDF save/export:
External link / second-launch focus:
Keyboard / focus / font / colors / screen reader:
Signed in after full process restart:
Doc edit present after restart:
Sheet edit present after restart:
Removal leaves Tauri intact / Qt profile retained after reinstall:
Sanitized failure stage or visible message, if any:
```

This is an installed-preview acceptance result. Production v3.0.0 and the new COPR channel still require their separate security, rights, protected-ref, signing, managed-update and cutover checks.
