# Disposable Fedora Qt WebEngine check for Proton Drive

This is an **app-specific, disposable engine check** for Proton Drive for Linux — AAHA (Tauri edition). It tests whether Proton Drive's current web Docs and Sheets workflows work in Fedora's Qt WebEngine Simple Browser. It does not change the shipped Tauri/WebKit app, propose a maintained Qt replacement, or establish release readiness. Only the owner can complete the authenticated test. Do not enter Proton credentials in this repository, a bug report, a terminal transcript, or an agent chat.

Simple Browser is a general browser with unrestricted navigation and tabs/windows. Its packaged sample source enables plugins, screen capture, and local-content remote access. It does not reproduce the Tauri app's Proton-only navigation policy or establish equivalent wrapper security. A pass here establishes Qt WebEngine flow feasibility on the tested host; any maintained AAHA wrapper still needs its own policy and security validation. [Qt Simple Browser](https://doc.qt.io/qt-6.11/qtwebengine-webenginewidgets-simplebrowser-example.html), [current Tauri policy](../../src-tauri/src/policy.rs).

## Evidence and test boundary

- The selected Fedora 45 x86_64 artifact is `qt6-qtwebengine-examples-6.11.2-4.fc45.x86_64.rpm`. [Fedora's package page](https://packages.fedoraproject.org/pkgs/qt6-qtwebengine/qt6-qtwebengine-examples/fedora-45.html) lists the Simple Browser executable and its source. The downloaded RPM at `/home/aiowner/.cache/aaha-proton-qt-probe/rpms/qt6-qtwebengine-examples-6.11.2-4.fc45.x86_64.rpm` was checked locally: SHA-256 `2874b5fba7b13f254da850c9ae0409f38098193105f8a9983b595e7e34282882`; `rpm -Kv` reported the OpenPGP header signature, header SHA-256 digest, and payload SHA-256 digest all `OK`. [RPM documents signature verification](https://rpm.org/docs/6.1.x/man/rpmkeys.8).
- The packaged `browser.cpp` creates a named `QWebEngineProfile` (`simplebrowser.` plus the Chromium version); `webview.cpp` routes new-tab requests to `createTab()`. Qt's [Simple Browser walkthrough](https://doc.qt.io/qt-6.11/qtwebengine-webenginewidgets-simplebrowser-example.html) describes both mechanisms. A named profile can keep persistent browser data; an off-the-record profile cannot. [QWebEngineProfile reference](https://doc.qt.io/qt-6.11/qwebengineprofile.html)
- Proton says its Drive web app requires a Proton Account sign-in and is available on Proton Free. Drive's **New → New document** and **New → New spreadsheet** actions launch the editors; Sheets opens a new tab. [Drive setup](https://proton.me/support/set-up-proton-drive), [Docs creation](https://proton.me/support/drive-create-edit-docs), [Sheets creation](https://proton.me/support/sheets-create)
- Proton says Docs and Sheets save changes automatically. Docs shows a **Saved** indicator next to the filename; both editors have version history inside the editor. [Autosave and version history](https://proton.me/support/version-history), [Docs Saved indicator](https://proton.me/support/drive-collaborate-in-docs)
- Proton's [recommended-browser article](https://proton.me/support/recommended-browsers) describes **Proton Mail**, not a Docs/Sheets Qt WebEngine support guarantee. Proton's [web sign-in troubleshooting](https://proton.me/support/common-login-problems) says JavaScript, session storage, and cookies must be enabled. Actual compatibility here remains to be measured.

An anonymous offscreen preflight kept Simple Browser alive for eight seconds and created profile directories, but emitted GPU context-loss errors. The launcher passed `bash -n`; a separate offscreen check confirmed that a second first-run attempt refuses the existing profile and `--resume` reuses it. None of these checks established that the Drive page loaded, that sign-in works, or that either editor works. Use an interactive Fedora 45 desktop session for the owner test below.

## Verify and launch the reviewed artifact

Use the exact RPM above. The following commands inspect the local artifact; they do not install it:

```bash
rpm_file=/home/aiowner/.cache/aaha-proton-qt-probe/rpms/qt6-qtwebengine-examples-6.11.2-4.fc45.x86_64.rpm
printf '%s  %s\n' '2874b5fba7b13f254da850c9ae0409f38098193105f8a9983b595e7e34282882' "$rpm_file" | sha256sum --check
rpm -Kv "$rpm_file"
rpm -qlp "$rpm_file" | rg '/simplebrowser/(bin/simplebrowser|browser.cpp|webview.cpp)$'
```

Choose one launch route on the Fedora 45 x86_64 test host. Before the first run, confirm `~/.local/share/aaha-proton-drive-qt-validation` is absent; the launcher refuses to reuse an existing profile at startup. If it exists, inspect it and finish or clean up that earlier session before starting a fresh validation.

1. **Install through Fedora's package manager:** First run `rpm -q qt6-qtwebengine`; this host currently has `qt6-qtwebengine-6.11.2-4.fc45.x86_64`. Then run `sudo dnf install /home/aiowner/.cache/aaha-proton-qt-probe/rpms/qt6-qtwebengine-examples-6.11.2-4.fc45.x86_64.rpm` and inspect DNF's proposed transaction before approving it. Stop if it would downgrade or otherwise change the reviewed Qt WebEngine runtime. DNF resolves the example package's dependencies; the [DNF5 install reference](https://dnf5.readthedocs.io/en/latest/commands/install.8.html) documents local RPM installation. Once installed, run `./run-simplebrowser.sh` from this directory.
2. **Use the already extracted package without installing the example RPM:** run `./run-simplebrowser.sh /home/aiowner/.cache/aaha-proton-qt-probe/extracted/usr/lib64/qt6/examples/webenginewidgets/simplebrowser/bin/simplebrowser`. The extracted binary's local SHA-256 is `c2f20575f9507ad6db91e48db0798fbd6b1bf912d57224ff41ff5db56b7b4ff4`. This route still needs compatible Qt runtime libraries on the host. [RPM's `rpm2cpio` documentation](https://ftp.rpm.org/max-rpm/s1-rpm-miscellania-rpm2cpio.html) explains package extraction.

`run-simplebrowser.sh` opens `https://drive.proton.me` and confines XDG config, data, cache, and state to `$HOME/.local/share/aaha-proton-drive-qt-validation`. For the full-restart check, run the same command with `--resume` immediately after the script name, reusing **the same directory and binary version**. The script does not sign in, automate web interactions, or remove the profile. Review the printed profile path before testing.

## Owner-only interactive test

Use an account the owner is authorized to use and harmless synthetic Doc/Sheet names and content. Do not create a second free account just for this check: [Proton's terms](https://proton.me/legal/terms) restrict multiple free accounts. This probe uses manual UI interaction. Do not share credentials or create sharing links. Keep credentials, two-factor codes, document contents, full URLs, and session data out of notes and screenshots.

1. Launch Simple Browser with the command above. Sign in directly through Proton's UI, including any two-factor step. **Check “Keep me signed in.”** Proton says this is required for the account session to survive a browser close and reopen; an unchecked box makes reauthentication expected, so it cannot test session retention. When device data backup is enabled, Proton treats this browser as a trusted device and saves a recovery file in browser storage. [Keep me signed in](https://proton.me/support/keep-me-signed-in), [device data backup](https://proton.me/support/device-data-recovery)
2. In Drive, create a new Doc. Record whether it opens, accepts a short synthetic marker and an edit, and shows **Saved**. Return to Drive, reopen the Doc, and confirm the name and edit persisted. Record each stage separately.
3. In Drive, create a new Sheet. Confirm its **new tab** opens in the same Simple Browser profile. Record whether it accepts a synthetic value and an edit and saves them. Return to Drive, reopen the Sheet, and confirm the edited value persisted. Record each stage separately. [Sheets cell editing](https://proton.me/support/sheets-manage-data)
4. Fully close all Simple Browser windows and make sure the process has exited. Launch the **same script, binary version, and profile** with `--resume`; do not update Qt between launches. Confirm whether the owner is still signed in without entering credentials; then reopen both test files and confirm their edits remain. Record session retention and each file's persistence separately. If sign-in is requested, mark session retention as failed, sign in manually, and continue the file-persistence checks.
5. If a step fails, note the stage, visible error category, Fedora/Qt package versions, and whether a comparison in the owner's normal browser behaves differently. The maintainer can then assess viable current Qt adjustments and any narrowly scoped fallback under the [Qt wrapper contract](https://github.com/aaha-repos/aaha-strategy/issues/7#issuecomment-7353724698). No fallback is demonstrated by this probe. Do not copy page URLs, console logs, screenshots, or network traces containing account or document data into the result.

### Privacy-safe result template

```text
Date / Fedora release / architecture:
Qt base / WebEngine / examples package versions:
Launch route: installed RPM | extracted binary
Interactive Drive page rendered: pass | fail | not tested
Owner sign-in: pass | fail | not tested
Docs open: pass | fail | not tested
Docs edit: pass | fail | not tested
Docs autosave: pass | fail | not tested
Docs reopen with edit: pass | fail | not tested
Sheets new tab/open: pass | fail | not tested
Sheets edit: pass | fail | not tested
Sheets autosave: pass | fail | not tested
Sheets reopen with edit: pass | fail | not tested
Same-profile full restart retained sign-in: pass | fail | not tested
Docs edit persisted after restart: pass | fail | not tested
Sheets edit persisted after restart: pass | fail | not tested
Sanitized failure stage and message (if any):
Candidate Qt adjustment or scoped fallback to assess (if needed):
Cleanup completed: yes | no
```

## Manual cleanup

Before deleting local data, the owner should sign out in Proton and select **Delete recovery-related information** in the sign-out dialog. Proton says this removes the trusted-device recovery file for that browser. [Device data backup removal](https://proton.me/support/device-data-recovery) Then fully exit Simple Browser. In Dolphin, show hidden files, inspect the exact path printed by the runner, and move only `~/.local/share/aaha-proton-drive-qt-validation` to Trash. Inspect that Trash entry before emptying it if permanent removal is intended. The owner may also delete the synthetic Doc and Sheet in Drive. If the example RPM was installed only for this test, the owner may remove `qt6-qtwebengine-examples` with DNF; leave the other Qt packages to normal package management. The cached RPM and extracted package under `/home/aiowner/.cache/aaha-proton-qt-probe/` may be deleted after the result is recorded.

No account step or cleanup is automated by this probe. A positive result is evidence for this exact Fedora/Qt/proton web flow at test time, not a support commitment from Proton or a decision to replace the Tauri implementation.
