#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

archive=${1:?Usage: verify-production-source.sh <source-tar.gz>}
if [[ ! -f "$archive" ]]; then
  printf 'Qt production source archive is missing: %s\n' "$archive" >&2
  exit 1
fi

seen_main=false
seen_icon=false
seen_desktop=false
seen_spec=false
seen_doc_license=false
while IFS= read -r path; do
  case "$path" in
    */src-qt/main.cpp) seen_main=true ;;
    */assets/qt/aaha-drive.svg) seen_icon=true ;;
    */packaging/fedora/proton-drive-aaha.desktop) seen_desktop=true ;;
    */packaging/fedora/proton-drive-aaha.spec) seen_spec=true ;;
    */LICENSES/CC-BY-4.0.txt) seen_doc_license=true ;;
    */src-tauri/*|*/assets/icon-source.png|*/frontend/*|*/package.json|*/package-lock.json|*/packaging/fedora/proton-drive-aaha-qt-preview.*)
      printf 'Qt production source archive contains legacy/provider material: %s\n' "$path" >&2
      exit 1
      ;;
  esac
done < <(tar -tzf "$archive")

if [[ "$seen_main" != true || "$seen_icon" != true || "$seen_desktop" != true ||
      "$seen_spec" != true || "$seen_doc_license" != true ]]; then
  printf 'Qt production source archive lacks required source, artwork or license\n' >&2
  exit 1
fi
printf 'Verified Qt-only production source archive\n'
