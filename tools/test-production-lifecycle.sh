#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Disposable unsigned rehearsal only. Never use this script for signed COPR acceptance.
set -euo pipefail

if [[ $# != 3 ]]; then
  printf 'Usage: test-production-lifecycle.sh <verified-tauri-v2-rpm> <verified-preview-rpm> <production-rpm>\n' >&2
  exit 2
fi
tauri=$(realpath "$1")
preview=$(realpath "$2")
production=$(realpath "$3")
repo_root=$(git rev-parse --show-toplevel)
for candidate in "$tauri" "$preview" "$production"; do
  [[ -f "$candidate" ]] || { printf 'Missing RPM: %s\n' "$candidate" >&2; exit 1; }
done
[[ $(rpm -qp --qf '%{NAME} %{VERSION}' "$tauri") == 'proton-drive-aaha 2.0.1' ]]
[[ $(rpm -qp --qf '%{NAME} %{VERSION}' "$preview") == 'proton-drive-aaha-qt-preview 3.0.0~preview' ]]
preview_identity=$(rpm -qp --qf '%{NAME} %{VERSION}-%{RELEASE}' "$preview")
"$repo_root/tools/verify-production-rpm.sh" "$production"

builder=localhost/aaha-fedora45-qt-production-builder:latest
podman image exists "$builder"

podman run --rm --shm-size=512m \
  --volume "$tauri:/tmp/tauri.rpm:ro,Z" \
  --volume "$production:/tmp/production.rpm:ro,Z" \
  "$builder" bash -euo pipefail -c '
    dnf --nogpgcheck -q -y install /tmp/tauri.rpm >/tmp/dnf-tauri.log 2>&1 || { cat /tmp/dnf-tauri.log; exit 1; }
    test "$(rpm -q --qf "%{VERSION}" proton-drive-aaha)" = 2.0.1
    mkdir -p /home/test/.local/share/com.adamandhisagents.protondrive /home/test/.local/share/aaha/proton-drive-qt/storage
    printf tauri > /home/test/.local/share/com.adamandhisagents.protondrive/sentinel
    printf qt > /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel
    dnf --nogpgcheck -q -y upgrade /tmp/production.rpm >/tmp/dnf-production.log 2>&1 || { cat /tmp/dnf-production.log; exit 1; }
    test "$(rpm -q --qf "%{VERSION}-%{RELEASE}" proton-drive-aaha)" = 3.0.0-4.fc45
    test "$(rpm -qf --qf "%{NAME}" /usr/bin/proton-drive-aaha)" = proton-drive-aaha
    test -f /usr/share/applications/proton-drive-aaha.desktop
    test -f /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg
    grep -Fxq Exec=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq Icon=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq "Name=AAHA Drive" /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq "Comment=Unofficial desktop app for Proton Drive" /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq StartupWMClass=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
    for old_icon in \
      /usr/share/icons/hicolor/32x32/apps/proton-drive-aaha.png \
      /usr/share/icons/hicolor/128x128/apps/proton-drive-aaha.png \
      /usr/share/icons/hicolor/256x256@2/apps/proton-drive-aaha.png \
      /usr/share/icons/hicolor/512x512/apps/proton-drive-aaha.png; do
      test ! -e "$old_icon"
    done
    test "$(cat /home/test/.local/share/com.adamandhisagents.protondrive/sentinel)" = tauri
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    dnf -q -y remove proton-drive-aaha >/tmp/dnf-remove.log 2>&1 || { cat /tmp/dnf-remove.log; exit 1; }
    test "$(cat /home/test/.local/share/com.adamandhisagents.protondrive/sentinel)" = tauri
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    dnf --nogpgcheck -q -y install /tmp/tauri.rpm >/tmp/dnf-rollback.log 2>&1 || { cat /tmp/dnf-rollback.log; exit 1; }
    test "$(rpm -q --qf "%{VERSION}" proton-drive-aaha)" = 2.0.1
    test "$(rpm -qf --qf "%{NAME}" /usr/bin/proton-drive-aaha)" = proton-drive-aaha
    test "$(rpm -qf --qf "%{NAME}" /usr/share/applications/proton-drive-aaha.desktop)" = proton-drive-aaha
    grep -Fxq Exec=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq Icon=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq StartupWMClass=com.adamandhisagents.protondrive /usr/share/applications/proton-drive-aaha.desktop
    for old_icon in \
      /usr/share/icons/hicolor/32x32/apps/proton-drive-aaha.png \
      /usr/share/icons/hicolor/128x128/apps/proton-drive-aaha.png \
      /usr/share/icons/hicolor/256x256@2/apps/proton-drive-aaha.png \
      /usr/share/icons/hicolor/512x512/apps/proton-drive-aaha.png; do
      test -f "$old_icon"
    done
    test ! -e /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg
    test "$(cat /home/test/.local/share/com.adamandhisagents.protondrive/sentinel)" = tauri
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    printf "tauri_upgrade_and_rollback=pass\n"
  '

podman run --rm --shm-size=512m \
  --volume "$preview:/tmp/preview.rpm:ro,Z" \
  --volume "$production:/tmp/production.rpm:ro,Z" \
  --env EXPECTED_PREVIEW_IDENTITY="$preview_identity" \
  "$builder" bash -euo pipefail -c '
    dnf --nogpgcheck -q -y install /tmp/preview.rpm >/tmp/dnf-preview.log 2>&1 || { cat /tmp/dnf-preview.log; exit 1; }
    mkdir -p /home/test/.local/share/aaha/proton-drive-qt/storage
    printf qt > /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel
    if dnf --nogpgcheck -q -y install /tmp/production.rpm >/tmp/dnf-conflict.log 2>&1; then
      printf "Production RPM unexpectedly installed beside preview\n" >&2
      exit 1
    fi
    test "$(rpm -q --qf "%{NAME}" proton-drive-aaha-qt-preview)" = proton-drive-aaha-qt-preview
    dnf -q -y remove proton-drive-aaha-qt-preview >/tmp/dnf-remove-preview.log 2>&1 || { cat /tmp/dnf-remove-preview.log; exit 1; }
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    dnf --nogpgcheck --no-docs -q -y install /tmp/production.rpm >/tmp/dnf-production.log 2>&1 || { cat /tmp/dnf-production.log; exit 1; }
    test "$(rpm -q --qf "%{VERSION}-%{RELEASE}" proton-drive-aaha)" = 3.0.0-4.fc45
    test ! -e /usr/share/doc/proton-drive-aaha/README.md
    for file in LICENSE NOTICE CC-BY-4.0.txt GPL-3.0-only.txt LGPL-3.0-only.txt; do
      test -s "/usr/share/licenses/proton-drive-aaha/$file"
    done
    printf "production_licenses_without_docs=pass\n"
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    dnf -q -y remove proton-drive-aaha >/tmp/dnf-remove-production.log 2>&1 || { cat /tmp/dnf-remove-production.log; exit 1; }
    ! rpm -q proton-drive-aaha >/dev/null
    test ! -e /usr/bin/proton-drive-aaha
    test ! -e /usr/share/applications/proton-drive-aaha.desktop
    test ! -e /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    dnf --nogpgcheck -q -y install /tmp/preview.rpm >/tmp/dnf-reinstall-preview.log 2>&1 || { cat /tmp/dnf-reinstall-preview.log; exit 1; }
    test "$(rpm -q --qf "%{NAME} %{VERSION}-%{RELEASE}" proton-drive-aaha-qt-preview)" = "$EXPECTED_PREVIEW_IDENTITY"
    test "$(rpm -qf --qf "%{NAME}" /usr/bin/proton-drive-aaha-qt-preview)" = proton-drive-aaha-qt-preview
    grep -Fxq Exec=proton-drive-aaha-qt-preview /usr/share/applications/proton-drive-aaha-qt-preview.desktop
    grep -Fxq Icon=proton-drive-aaha-qt-preview /usr/share/applications/proton-drive-aaha-qt-preview.desktop
    test -f /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha-qt-preview.svg
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    printf "preview_conflict_and_profile_handoff=pass\n"
  '
