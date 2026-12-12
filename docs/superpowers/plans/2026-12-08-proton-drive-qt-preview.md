<!-- SPDX-License-Identifier: CC-BY-4.0 -->
# Proton Drive Qt Preview Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build an installable Fedora 45 x86_64 Qt preview that the owner can use to accept Drive, Docs, Sheets, downloads, sign-in persistence, and the eventual profile cutover.

**Architecture:** A C++ Qt Widgets window hosts Qt WebEngine through a named, persistent profile. One session owns all pages, windows, downloads, and the cross-edition single-instance name; a separate preview executable/RPM/desktop entry leaves Tauri v2.0.1 untouched. The preview is tested locally without an account and then on the owner's physical Fedora KDE workstation.

**Tech Stack:** C++20, CMake/Ninja, Qt 6.11 Widgets/WebEngineWidgets/Network/DBus/Test, CTest, Fedora RPM, GitHub Actions with a Fedora container.

**Spec:** [Proton Drive Qt replacement design](../specs/2026-12-08-proton-drive-qt-replacement-design.md)

## Global Constraints

- First target is Fedora 45 x86_64 KDE Plasma, with Qt 6.11.2 from Fedora packages. Other platforms need separate qualification.
- Start at `https://drive.proton.me/`; main title `Proton Drive`, initial size 1360×860, minimum 800×560.
- Preview executable, RPM, and desktop identity differ from Tauri; the future production Qt executable uses the same explicit XDG Qt profile path and single-instance socket name.
- The Tauri profile is never read, copied, overwritten, or removed; the owner signs in to Qt once.
- Top-level Proton HTTPS origins stay in-app; other HTTP(S) and `mailto:` go to the system handler; unsafe schemes are denied. `about:blank` is limited to popup bootstrap. Do not grant blanket `blob:`/`data:` top-level access.
- No page-to-native bridge, AAHA telemetry, content or URL logging, remote debugging, or disabled renderer sandbox. Push service stays off.
- Use original AAHA artwork and an unofficial identity. Do not package the existing Proton-derived icon.
- User-provided CI policy update: a GitHub Ubuntu host is acceptable when the job runs in a Fedora container. Verify strategy #9 reflects this before changing CI. Keep unreviewed PR code from running in a privileged context.
- No public preview, COPR publication, production cutover, or release tag before the design's exact-artifact, rights, security, managed-channel, and owner checks.

## File Map

- `CMakeLists.txt`: Qt target, tests, CTest, and install rules; `src-qt/main.cpp`: application identity, start URL, and single-instance startup.
- `src-qt/navigation_policy.{h,cpp}`: pure top-level URL classification; `tests/qt/test_navigation_policy.cpp`: host, scheme, and bootstrap cases.
- `src-qt/browser_session.{h,cpp}`: named profile, stable XDG paths, cookies, permissions, push setting, and window ownership; `tests/qt/test_browser_session.cpp`: persistence and preview/production path invariants.
- `src-qt/single_instance.{h,cpp}`: QLocalServer/QLocalSocket focus handoff using one cross-edition socket; `tests/qt/test_single_instance.cpp`: secondary-launch and stale-socket cases.
- `src-qt/drive_page.{h,cpp}`: guarded main-frame navigation and provider permission defaults; `src-qt/drive_window.{h,cpp}`: Qt-owned window, guarded popup views, title and close lifecycle; `tests/qt/test_drive_window.cpp`: local anonymous popup and shared-profile checks.
- `src-qt/download_manager.{h,cpp}`: per-request download destination, collision allocation, completion; `src-qt/desktop_integration.{h,cpp}`: local notification and Show in folder; `tests/qt/test_download_manager.cpp`: filename and outcome cases.
- `assets/qt/aaha-drive.svg`, `packaging/fedora/proton-drive-aaha-qt-preview.desktop`, `packaging/fedora/proton-drive-aaha-qt-preview.spec`: original artwork and non-conflicting preview package.
- `tools/build-preview-rpm.sh`, `tools/verify-preview-rpm.sh`: exact-commit local RPM/SRPM build and artifact inspection.
- `.github/workflows/ci.yml`, `.github/workflows/release.yml`: Fedora-container, untrusted-PR-safe validation and containment of the old three-format publisher.
- `README.md`, `PRIVACY.md`, `NOTICE`, `CHANGELOG.md`, `docs/testing/fedora-qt-preview.md`: accurate preview instructions, Chromium/Google disclosure, rights and owner acceptance record.

## Review Focus

1. `https://proton.me.evil.example/` and `https://proton.me@evil.example/` must never become internal navigation; Task 1 pins both cases.
2. `about:blank` may start a related popup but must not allow arbitrary main-window navigation; Tasks 1 and 4 pin that distinction.
3. Two downloads with the same suggested name, including simultaneous requests, must never overwrite either file; Task 5 pins reserved and existing names.
4. Preview and production must use one stable Qt profile and single-instance socket despite different app names; Tasks 2 and 3 pin both identities.
5. A failed download or missing notification service must leave the UI responsive and give an honest local outcome; Task 5 pins outcome text and fallback behavior.

---

### Task 1: Qt build and navigation policy

**Files:** Create `CMakeLists.txt`, `src-qt/navigation_policy.{h,cpp}`, `tests/qt/test_navigation_policy.cpp`.

**Interfaces:** Produce `enum class NavigationDecision { Internal, External, Deny };` and `NavigationDecision classifyTopLevel(const QUrl &url, bool popupBootstrap = false);` in `navigation_policy.h`.

- [ ] **Step 1: Write the failing Qt Test cases.** `test_navigation_policy.cpp` asserts internal for `https://drive.proton.me/` and `https://docs.proton.me/`, external for HTTP Proton, other HTTPS and `mailto:`, deny for deceptive hosts, `file:`, `javascript:`, unknown schemes, `blob:` and `data:`; `about:blank` is internal only when `popupBootstrap=true`.
- [ ] **Step 2: Configure and run the test.** `cmake -S . -B build/qt -G Ninja -DBUILD_TESTING=ON && cmake --build build/qt && ctest --test-dir build/qt --output-on-failure`; expected failure is missing policy implementation.
- [ ] **Step 3: Implement `classifyTopLevel`.** Parse `QUrl::host()` as a hostname, require HTTPS and exact `proton.me` or a `.`-delimited subdomain, and handle the explicit popup bootstrap flag.
- [ ] **Step 4: Rerun CTest.** Expect all policy cases to pass; commit the build and policy files.

### Task 2: Persistent browser session

**Files:** Create `src-qt/browser_session.{h,cpp}`, `tests/qt/test_browser_session.cpp`; modify `CMakeLists.txt`.

**Interfaces:** Produce `struct ProfilePaths { QString storage; QString cache; }; ProfilePaths profilePaths(const QString &genericData, const QString &genericCache);` and `QWebEngineProfile *BrowserSession::profile() const;`. All later views receive this one profile.

- [ ] **Step 1: Write failing path and profile tests.** Assert `profilePaths` yields one `aaha/proton-drive-qt` path regardless of preview/production app name, differs from the Tauri identifier and Simple Browser profile, and the constructed profile is disk-backed with persistent cookies and push off.
- [ ] **Step 2: Run `ctest --test-dir build/qt --output-on-failure`.** Expect missing session symbols or assertion failure.
- [ ] **Step 3: Implement `BrowserSession`.** Construct `QWebEngineProfile` with a storage name; set explicit `QStandardPaths::GenericDataLocation` and `GenericCacheLocation` paths, cookie and permission policy, and `setPushServiceEnabled(false)` before creating a page. Make profile ownership and window lifetime explicit.
- [ ] **Step 4: Rerun CTest and commit.** Verify `isOffTheRecord()==false` and no profile path is derived from executable or desktop ID.

### Task 3: Cross-edition single instance

**Files:** Create `src-qt/single_instance.{h,cpp}`, `tests/qt/test_single_instance.cpp`; modify `src-qt/main.cpp`, `CMakeLists.txt`.

**Interfaces:** Produce `bool SingleInstance::acquireOrActivate();` and an `activationRequested` signal; use the constant socket name `aaha-proton-drive-qt` for both editions.

- [ ] **Step 1: Write failing tests.** A second instance with the same socket activates the first and exits; a stale socket can be recovered only after connection fails; different app names cannot acquire the socket together.
- [ ] **Step 2: Run the focused CTest target.** Expect missing implementation.
- [ ] **Step 3: Implement QLocalServer/QLocalSocket handoff.** Keep the server alive for the application lifetime and restore/focus the main window on activation. Do not delete a live server's socket.
- [ ] **Step 4: Rerun CTest and commit.** Include a real second-process anonymous check where practical.

### Task 4: Guarded Qt window and Docs/Sheets popups

**Files:** Create `src-qt/drive_page.{h,cpp}`, `src-qt/drive_window.{h,cpp}`, `tests/qt/test_drive_window.cpp`; modify `src-qt/browser_session.{h,cpp}`, `src-qt/main.cpp`, `CMakeLists.txt`.

**Interfaces:** `DrivePage` overrides `acceptNavigationRequest`; `DriveView` overrides `createWindow`; `BrowserSession` creates a `DriveWindow`/guarded page using its profile for each related popup.

- [ ] **Step 1: Write failing anonymous tests.** Check main title/size, shared profile in a popup, recursive page policy, popup close ownership, and `about:blank` bootstrap versus arbitrary top-level navigation. Do not test account content locally.
- [ ] **Step 2: Run the focused CTest target.** Expect missing window/page implementation.
- [ ] **Step 3: Implement the shell.** Use the Qt Simple Browser `QWebEngineView::createWindow` pattern so browser-created windows stay related; give every view a guarded page, and set `JavascriptCanOpenWindows=true`. Apply the policy to main-frame navigation and external handoff. Start at `https://drive.proton.me/`, update title with a `Proton Drive` fallback, keep certificate errors visible, and use default-deny site permissions with only evidence-backed exceptions.
- [ ] **Step 4: Build and run CTest and an anonymous shell start.** Confirm no crash, popup leak, remote-debug flag or disabled sandbox; commit the shell.

### Task 5: Downloads and KDE desktop actions

**Files:** Create `src-qt/download_manager.{h,cpp}`, `src-qt/desktop_integration.{h,cpp}`, `tests/qt/test_download_manager.cpp`; modify `src-qt/browser_session.{h,cpp}`, `CMakeLists.txt`.

**Interfaces:** `DownloadManager` consumes `QWebEngineProfile::downloadRequested(QWebEngineDownloadRequest *)`; `QString uniqueDownloadName(const QString &suggested, const QDir &directory, const QSet<QString> &reserved);` reserves names per active request; `void DesktopIntegration::notifyDownload(const QString &path, bool success);` reports locally.

- [ ] **Step 1: Write failing tests.** Cover existing file, concurrent same-name reservation, path-like suggested name, empty name, successful completion, failure, and unavailable notification service. Assert no overwrite and no account URL/content in messages.
- [ ] **Step 2: Run the focused CTest target.** Expect missing functions.
- [ ] **Step 3: Implement request lifecycle.** Choose XDG Downloads, allocate a collision-safe basename, set the request path before `accept()`, track each request object through completion, release its reservation, and report actual outcome. Use freedesktop notifications with a Show in folder action and a non-blocking fallback when the service is unavailable.
- [ ] **Step 4: Rerun CTest and an anonymous download smoke check.** Inspect the saved file and desktop action; commit the download integration.

### Task 6: Exact-commit preview RPM

**Files:** Create `assets/qt/aaha-drive.svg`, `packaging/fedora/proton-drive-aaha-qt-preview.desktop`, `packaging/fedora/proton-drive-aaha-qt-preview.spec`, `tools/build-preview-rpm.sh`, `tools/verify-preview-rpm.sh`; modify `CMakeLists.txt`.

**Interfaces:** `tools/build-preview-rpm.sh <git-revision>` produces one preview RPM, one SRPM and SHA256 hashes from a clean exact revision; `tools/verify-preview-rpm.sh <rpm-path>` verifies identity, dependencies and installed paths.

- [ ] **Step 1: Add a failing package inspection check.** It must reject a preview RPM that owns Tauri's executable/desktop/icon paths, lacks the original AAHA icon, or carries an AppImage/DEB release path.
- [ ] **Step 2: Run the check against the absent candidate.** Expect a missing RPM failure.
- [ ] **Step 3: Add CMake install rules, an original SVG, desktop entry and Fedora spec.** Name the preview `proton-drive-aaha-qt-preview` with version `3.0.0~preview`; use Fedora CMake macros and validate the desktop entry. Do not package the provider-derived icon.
- [ ] **Step 4: Commit packaging and scripts.** Record the exact Git revision that will become the preview source.
- [ ] **Step 5: Build that clean revision, then run `rpm -qip`, `rpm -qlp`, `rpm -qp --requires`, `desktop-file-validate`, `sha256sum`, and the verification script.** Expect an installable Fedora 45 x86_64 RPM and a source RPM.

### Task 7: CI containment, disclosure and owner acceptance guide

**Files:** Modify `.github/workflows/ci.yml`, `.github/workflows/release.yml`, `README.md`, `PRIVACY.md`, `NOTICE`, `CHANGELOG.md`; create `docs/testing/fedora-qt-preview.md`.

**Interfaces:** Manually dispatched Fedora-container CI checks the Qt build and tests from a reviewed commit; the old three-format publisher cannot publish a Qt release. The guide records revision, RPM SHA256, Fedora/Qt versions and sanitized outcome per flow.

- [ ] **Step 1: Verify the strategy #9 update.** Read the live issue and document the Fedora-container allowance. Resolve a mismatch before changing CI.
- [ ] **Step 2: Replace automatic PR execution with a reviewed manual workflow.** Use `workflow_dispatch` with a Fedora 45 container on a GitHub runner for the Qt build/tests; allow no PR or branch-push trigger, secrets, signing or publishing. Remove or disable the old Ubuntu WebKitGTK three-format release workflow.
- [ ] **Step 3: Check workflow syntax and run the same Fedora checks locally.** Expect CMake/CTest and RPM inspection to pass; treat hosted CI as additional evidence only after it runs.
- [ ] **Step 4: Audit the exact Fedora Qt candidate anonymously.** Review package configuration and runtime network requests for Google endpoints, keep push off, and update `PRIVACY.md` and `NOTICE` with observed behavior and licenses. Do not use an account, credentials, document content or full account URLs in the audit record.
- [ ] **Step 5: Update README and acceptance guide.** Record fresh Qt sign-in, profile isolation, Drive/Docs/Sheets, file picker, folder upload where offered, drag-and-drop, clipboard, document previews, repeated downloads/notification actions, popup, keyboard/accessibility, external-link, restart, preview uninstall and profile-retention checks for the owner's physical Fedora KDE host. Note that COPR and production v3.0.0 need separate post-preview gates.
- [ ] **Step 6: Review and commit all changes.** Run `git diff --check`, CTest and source/rights checks; commit the final preview revision, rebuild its RPM from that clean commit, inspect its digest and payload, then create a draft PR. Share that exact RPM digest and guide with the owner for their private-host test.

## After the Preview

The owner performs the exact-artifact account test on their physical Fedora 45 x86_64 KDE host and returns sanitized results. A separate production/COPR plan then handles the protected ref, security contacts and private reporting, exact-revision signing and publication, Tauri-to-Qt package upgrade, profile cutover, managed DNF updates and final rights review. The preview plan never treats the earlier Simple Browser result as production acceptance.
