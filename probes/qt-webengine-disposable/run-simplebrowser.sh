#!/usr/bin/env bash
# Disposable Qt WebEngine engine check for Proton Drive. No account automation.
set -euo pipefail
umask 077

mode=start
if [[ ${1:-} == --resume ]]; then
    mode=resume
    shift
fi
if (( $# > 1 )); then
    printf 'Usage: %s [--resume] [simplebrowser-binary]\n' "$0" >&2
    exit 2
fi

browser_bin=${1:-}
if [[ -z "$browser_bin" ]]; then
    browser_bin=$(rpm -ql qt6-qtwebengine-examples 2>/dev/null \
        | awk '/\/webenginewidgets\/simplebrowser\/bin\/simplebrowser$/ && !found { found=$0 }
               END { if (found) print found }') || browser_bin=
fi
if [[ ! -x "$browser_bin" ]]; then
    printf 'Qt Simple Browser was not found in qt6-qtwebengine-examples.\n' >&2
    printf 'Inspect the installed package with: rpm -ql qt6-qtwebengine-examples\n' >&2
    exit 1
fi

: "${HOME:?HOME is required}"
profile_root="$HOME/.local/share/aaha-proton-drive-qt-validation"
if [[ -L "$profile_root" || ( -e "$profile_root" && ! -d "$profile_root" ) ]]; then
    printf 'Refusing unexpected profile path: %s\n' "$profile_root" >&2
    exit 1
fi
if [[ $mode == start && -e "$profile_root" ]]; then
    printf 'A profile already exists at %s\n' "$profile_root" >&2
    printf 'Inspect it first; use --resume only for the same validation session.\n' >&2
    exit 1
fi
if [[ $mode == resume && ! -d "$profile_root" ]]; then
    printf 'No profile to resume at %s\n' "$profile_root" >&2
    exit 1
fi
install -d -m 700 "$profile_root/config" "$profile_root/data" "$profile_root/cache" "$profile_root/state"
printf 'Disposable Qt profile: %s\n' "$profile_root"

exec env -u QTWEBENGINE_CHROMIUM_FLAGS \
    -u QTWEBENGINE_DISABLE_SANDBOX \
    -u QTWEBENGINE_REMOTE_DEBUGGING \
    XDG_CONFIG_HOME="$profile_root/config" \
    XDG_DATA_HOME="$profile_root/data" \
    XDG_CACHE_HOME="$profile_root/cache" \
    XDG_STATE_HOME="$profile_root/state" \
    "$browser_bin" https://drive.proton.me
