#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

if [[ $# != 2 ]]; then
  printf 'Usage: test-verify-production-source.sh <valid-source-tar.gz> <exact-40-character-git-sha>\n' >&2
  exit 2
fi
archive=$(realpath -- "$1")
revision=$2
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
verifier="$script_dir/verify-production-source.sh"
temp_dir=$(mktemp -d)
trap 'rm -rf -- "$temp_dir"' EXIT

expect_rejected() {
  local label=$1 reason=$2 candidate=$3 output
  if output=$("$verifier" "$candidate" "$revision" 2>&1); then
    printf '%s unexpectedly passed verification\n' "$label" >&2
    exit 1
  fi
  if [[ "$output" != *"$reason"* ]]; then
    printf '%s failed for the wrong reason: %s\n' "$label" "$output" >&2
    exit 1
  fi
  printf '%s=rejected\n' "$label"
}

"$verifier" "$archive" "$revision" >/dev/null
printf 'valid_source=accepted\n'

cp -- "$archive" "$temp_dir/truncated.tar.gz"
truncate -s -12 "$temp_dir/truncated.tar.gz"
expect_rejected truncated_gzip 'archive is corrupt' "$temp_dir/truncated.tar.gz"

printf 'not a tar archive\n' | gzip -n > "$temp_dir/invalid-tar.gz"
expect_rejected invalid_tar 'archive is corrupt' "$temp_dir/invalid-tar.gz"

gzip -dc -- "$archive" > "$temp_dir/reviewed.tar"
mkdir -p "$temp_dir/proton-drive-aaha-3.0.0/src-qt"
printf 'tampered main source\n' > "$temp_dir/proton-drive-aaha-3.0.0/src-qt/main.cpp"
cp -- "$temp_dir/reviewed.tar" "$temp_dir/duplicate.tar"
tar -rf "$temp_dir/duplicate.tar" -C "$temp_dir" proton-drive-aaha-3.0.0/src-qt/main.cpp
test "$(git get-tar-commit-id < "$temp_dir/duplicate.tar")" = "$revision"
gzip -n -c "$temp_dir/duplicate.tar" > "$temp_dir/duplicate.tar.gz"
expect_rejected duplicate_main 'missing, duplicate or unexpected paths' "$temp_dir/duplicate.tar.gz"

printf 'unlisted payload\n' > "$temp_dir/unlisted.txt"
cp -- "$temp_dir/reviewed.tar" "$temp_dir/unlisted.tar"
tar -rf "$temp_dir/unlisted.tar" -C "$temp_dir" unlisted.txt
gzip -n -c "$temp_dir/unlisted.tar" > "$temp_dir/unlisted.tar.gz"
expect_rejected unlisted_path 'missing, duplicate or unexpected paths' "$temp_dir/unlisted.tar.gz"

cp -- "$temp_dir/reviewed.tar" "$temp_dir/changed-bytes.tar"
python3 - "$temp_dir/changed-bytes.tar" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
archive = bytearray(path.read_bytes())
target = b"proton-drive-aaha-3.0.0/src-qt/main.cpp"
offset = 0
found = False
while offset + 512 <= len(archive):
    header = archive[offset : offset + 512]
    if not any(header):
        break
    name = bytes(header[:100]).split(b"\0", 1)[0]
    size = int(bytes(header[124:136]).strip(b" \0") or b"0", 8)
    if name == target:
        if size == 0:
            raise SystemExit("main.cpp has no bytes to mutate")
        archive[offset + 512] ^= 1
        path.write_bytes(archive)
        found = True
        break
    offset += 512 + ((size + 511) // 512) * 512
if not found:
    raise SystemExit("main.cpp was not found in the tar archive")
PY
gzip -n -c "$temp_dir/changed-bytes.tar" > "$temp_dir/changed-bytes.tar.gz"
expect_rejected changed_file_bytes 'bytes differ from reviewed Git commit' "$temp_dir/changed-bytes.tar.gz"
