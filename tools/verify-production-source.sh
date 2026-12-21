#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

if [[ $# != 2 || ! "$2" =~ ^[0-9a-f]{40}$ ]]; then
  printf 'Usage: verify-production-source.sh <source-tar.gz> <exact-40-character-git-sha>\n' >&2
  exit 2
fi
archive=$1
expected_revision=$2
if [[ ! -f "$archive" ]]; then
  printf 'Qt production source archive is missing: %s\n' "$archive" >&2
  exit 1
fi

temp_dir=$(mktemp -d)
trap 'rm -rf -- "$temp_dir"' EXIT
if ! gzip -dc -- "$archive" > "$temp_dir/source.tar" ||
   ! tar -tf "$temp_dir/source.tar" > "$temp_dir/manifest"; then
  printf 'Qt production source archive is corrupt\n' >&2
  exit 1
fi
if ! embedded_revision=$(git get-tar-commit-id < "$temp_dir/source.tar"); then
  printf 'Qt production source archive lacks an embedded Git revision\n' >&2
  exit 1
fi
if [[ "$embedded_revision" != "$expected_revision" ]]; then
  printf 'Qt production source archive revision does not match %s\n' "$expected_revision" >&2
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
    */src-tauri|*/src-tauri/*|*/assets/icon-source.png|*/frontend|*/frontend/*|*/package.json|*/package-lock.json|*/packaging/fedora/proton-drive-aaha-qt-preview.*|*.AppImage|*.deb)
      printf 'Qt production source archive contains legacy/provider material: %s\n' "$path" >&2
      exit 1
      ;;
  esac
done < "$temp_dir/manifest"

if [[ "$seen_main" != true || "$seen_icon" != true || "$seen_desktop" != true ||
      "$seen_spec" != true || "$seen_doc_license" != true ]]; then
  printf 'Qt production source archive lacks required source, artwork or license\n' >&2
  exit 1
fi
printf 'Verified Qt-only production source archive\n'
