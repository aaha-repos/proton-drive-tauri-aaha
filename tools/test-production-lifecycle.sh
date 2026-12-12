#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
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
    test "$(rpm -q --qf "%{VERSION}-%{RELEASE}" proton-drive-aaha)" = 3.0.0-1.fc45
    test "$(rpm -qf --qf "%{NAME}" /usr/bin/proton-drive-aaha)" = proton-drive-aaha
    test -f /usr/share/applications/proton-drive-aaha.desktop
    test -f /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg
    grep -Fxq Exec=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
    grep -Fxq Icon=proton-drive-aaha /usr/share/applications/proton-drive-aaha.desktop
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
    printf "tauri_upgrade_and_rollback=pass\n"
  '

podman run --rm --shm-size=512m \
  --volume "$preview:/tmp/preview.rpm:ro,Z" \
  --volume "$production:/tmp/production.rpm:ro,Z" \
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
    dnf --nogpgcheck -q -y install /tmp/production.rpm >/tmp/dnf-production.log 2>&1 || { cat /tmp/dnf-production.log; exit 1; }
    test "$(rpm -q --qf "%{VERSION}-%{RELEASE}" proton-drive-aaha)" = 3.0.0-1.fc45
    test "$(cat /home/test/.local/share/aaha/proton-drive-qt/storage/sentinel)" = qt
    printf "preview_conflict_and_profile_handoff=pass\n"
  '
