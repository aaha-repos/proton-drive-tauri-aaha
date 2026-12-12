#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

archive=${1:?Usage: verify-preview-source.sh <source-tar.gz>}
if [[ ! -f "$archive" ]]; then
  printf 'Qt source archive is missing: %s\n' "$archive" >&2
  exit 1
fi

seen_qt=false
seen_icon=false
while IFS= read -r path; do
  case "$path" in
    */src-qt/main.cpp) seen_qt=true ;;
    */assets/qt/aaha-drive.svg) seen_icon=true ;;
    */src-tauri/*|*/assets/icon-source.png|*/frontend/*|*/package.json|*/package-lock.json)
      printf 'Qt source archive contains legacy/provider material: %s\n' "$path" >&2
      exit 1
      ;;
  esac
done < <(tar -tzf "$archive")

if [[ "$seen_qt" != true || "$seen_icon" != true ]]; then
  printf 'Qt source archive lacks required Qt code or original artwork\n' >&2
  exit 1
fi
printf 'Verified Qt-only source archive\n'
