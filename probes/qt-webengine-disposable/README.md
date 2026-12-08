# Disposable Fedora Qt WebEngine check for Proton Drive

This is an **app-specific, disposable engine check** for Proton Drive for Linux — AAHA (Tauri edition). It tests whether Proton Drive's current web Docs and Sheets workflows work in Fedora's Qt WebEngine Simple Browser. It does not change the shipped Tauri/WebKit app, propose a maintained Qt replacement, or establish release readiness. Only the owner can complete the authenticated test. Do not enter Proton credentials in this repository, a bug report, a terminal transcript, or an agent chat.

Simple Browser is a general browser with unrestricted navigation and tabs/windows. Its packaged sample source enables plugins, screen capture, and local-content remote access. It does not reproduce the Tauri app's Proton-only navigation policy or establish equivalent wrapper security. A pass here establishes Qt WebEngine flow feasibility on the tested host; any maintained AAHA wrapper still needs its own policy and security validation. [Qt Simple Browser](https://doc.qt.io/qt-6.11/qtwebengine-webenginewidgets-simplebrowser-example.html), [current Tauri policy](https://github.com/aaha-repos/proton-drive-tauri-aaha/blob/38aa664de51396e19cd38dc4a9a93f70a4421f06/src-tauri/src/policy.rs).

## Evidence and test boundary

- The development host reviewed Fedora 45 x86_64 `qt6-qtwebengine-examples-6.11.2-4.fc45.x86_64.rpm`. [Fedora's package page](https://packages.fedoraproject.org/pkgs/qt6-qtwebengine/qt6-qtwebengine-examples/fedora-45.html) lists the Simple Browser executable and its source. The RPM's local SHA-256 was `2874b5fba7b13f254da850c9ae0409f38098193105f8a9983b595e7e34282882`; `rpm -Kv` reported its OpenPGP header signature and header/payload SHA-256 digests `OK`. This evidence identifies the development host's package, not the package installed on the owner's separate host. [RPM signature verification](https://rpm.org/docs/6.1.x/man/rpmkeys.8)
- The packaged `browser.cpp` creates a named `QWebEngineProfile` (`simplebrowser.` plus the Chromium version); `webview.cpp` routes new-tab requests to `createTab()`. Qt's [Simple Browser walkthrough](https://doc.qt.io/qt-6.11/qtwebengine-webenginewidgets-simplebrowser-example.html) describes both mechanisms. A named profile can keep persistent browser data; an off-the-record profile cannot. [QWebEngineProfile reference](https://doc.qt.io/qt-6.11/qwebengineprofile.html)
- Proton says its Drive web app requires a Proton Account sign-in and is available on Proton Free. Drive's **New → New document** and **New → New spreadsheet** actions launch the editors; Sheets opens a new tab. [Drive setup](https://proton.me/support/set-up-proton-drive), [Docs creation](https://proton.me/support/drive-create-edit-docs), [Sheets creation](https://proton.me/support/sheets-create)
- Proton says Docs and Sheets save changes automatically. Docs shows a **Saved** indicator next to the filename; both editors have version history inside the editor. [Autosave and version history](https://proton.me/support/version-history), [Docs Saved indicator](https://proton.me/support/drive-collaborate-in-docs)
- Proton's [recommended-browser article](https://proton.me/support/recommended-browsers) describes **Proton Mail**, not a Docs/Sheets Qt WebEngine support guarantee. Proton's [web sign-in troubleshooting](https://proton.me/support/common-login-problems) says JavaScript, session storage, and cookies must be enabled. Actual compatibility here remains to be measured.

On the development host, an anonymous offscreen preflight kept Simple Browser alive for eight seconds and created profile directories, but emitted GPU context-loss errors. The launcher passed `bash -n`; a separate offscreen check confirmed that a second first-run attempt refuses the existing profile and `--resume` reuses it. None of these checks established that the Drive page loaded, that sign-in works, or that either editor works. No account test has run on the owner's separate host.

## Transfer and launch on the owner's Fedora 45 x86_64 host

Transfer this README and `run-simplebrowser.sh` together to the separate host. The owner reports that `qt6-qtwebengine-examples` is already installed there, so the development host's RPM and extracted binary are not needed. The owner reported `qt6-qtbase-6.11.2-3.fc45.x86_64`, `qt6-qtwebengine-6.11.2-4.fc45.x86_64`, and `qt6-qtwebengine-examples-6.11.2-4.fc45.x86_64`, matching the development host's reviewed package versions. Recheck them at test time before signing in:

```bash
cat /etc/fedora-release
uname -m
rpm -q qt6-qtbase qt6-qtwebengine qt6-qtwebengine-examples
rpm -V qt6-qtwebengine-examples
rpm -ql qt6-qtwebengine-examples | grep '/webenginewidgets/simplebrowser/bin/simplebrowser$'
```

`rpm -V` should print nothing for an unmodified installed package; a mismatch needs review before the signed-in test. If the Qt package versions have changed, pause for a source recheck. Check the transferred script's SHA-256 against the digest in the [strategy validation ticket](https://github.com/aaha-repos/aaha-strategy/issues/16), and run `bash -n ./run-simplebrowser.sh`. Check that `~/.local/share/aaha-proton-drive-qt-validation` is absent before the first run. If it exists, inspect it and finish or clean up that earlier session before starting a fresh validation.

From a terminal in the owner's normal Fedora KDE graphical session, as that owner account, enter the directory containing the two transferred files and launch the installed Simple Browser. Do not use a headless or SSH session for the compatibility result:

```bash
bash ./run-simplebrowser.sh
```

The launcher locates Simple Browser in the installed Fedora package, opens `https://drive.proton.me`, and confines XDG config, data, cache, and state to `$HOME/.local/share/aaha-proton-drive-qt-validation`. For the full-restart check, run `bash ./run-simplebrowser.sh --resume` from the same directory, reusing **the same profile and binary version**. The script does not sign in, automate web interactions, or remove the profile. Review the printed profile path before testing.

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
Installed Simple Browser path:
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

Before deleting local data, the owner should sign out in Proton and select **Delete recovery-related information** in the sign-out dialog. Proton says this removes the trusted-device recovery file for that browser. [Device data backup removal](https://proton.me/support/device-data-recovery) Then fully exit Simple Browser. In Dolphin, show hidden files, inspect the exact path printed by the runner, and move only `~/.local/share/aaha-proton-drive-qt-validation` to Trash. Inspect that Trash entry before emptying it if permanent removal is intended. The owner may also delete the synthetic Doc and Sheet in Drive. The already installed Fedora examples package can remain under normal package management.

No account step or cleanup is automated by this probe. A positive result is evidence for this exact Fedora/Qt/proton web flow at test time, not a support commitment from Proton or a decision to replace the Tauri implementation.
