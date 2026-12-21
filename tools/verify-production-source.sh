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

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
repo_root=$(git -C "$script_dir" rev-parse --show-toplevel)
if ! git -C "$repo_root" cat-file -e "$expected_revision^{commit}"; then
  printf 'Reviewed Git commit is unavailable: %s\n' "$expected_revision" >&2
  exit 1
fi

# This is the source inclusion contract in build-production-rpm.sh. Recreate
# the archive from the reviewed commit so duplicate names, unexpected paths,
# altered metadata and altered file bytes cannot hide behind its Git SHA.
if ! git -C "$repo_root" archive --format=tar --prefix=proton-drive-aaha-3.0.0/ \
    "$expected_revision" -- \
    CMakeLists.txt src-qt tests/qt assets/qt/aaha-drive-folder.svg \
    packaging/fedora/Containerfile.production \
    packaging/fedora/proton-drive-aaha.desktop \
    packaging/fedora/proton-drive-aaha.spec \
    tools/build-production-rpm.sh tools/verify-production-rpm.sh \
    tools/verify-production-source.sh tools/test-production-lifecycle.sh \
    LICENSE LICENSES/CC-BY-4.0.txt LICENSES/GPL-3.0-only.txt LICENSES/LGPL-3.0-only.txt \
    README.md PRIVACY.md SECURITY.md NOTICE CHANGELOG.md \
    docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md \
    docs/research/2026-12-08-proton-drive-qt-provider-rights.md \
    docs/testing/fedora-qt-production.md > "$temp_dir/expected.tar"; then
  printf 'Could not recreate Qt production source archive from reviewed commit\n' >&2
  exit 1
fi
tar -tf "$temp_dir/expected.tar" > "$temp_dir/expected-manifest"
if ! cmp -s "$temp_dir/manifest" "$temp_dir/expected-manifest"; then
  printf 'Qt production source archive has missing, duplicate or unexpected paths\n' >&2
  exit 1
fi
if ! cmp -s "$temp_dir/source.tar" "$temp_dir/expected.tar"; then
  printf 'Qt production source archive bytes differ from reviewed Git commit\n' >&2
  exit 1
fi
printf 'Verified Qt-only production source archive\n'
