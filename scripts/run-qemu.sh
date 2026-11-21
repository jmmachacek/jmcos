set -eu

corner_key=NSConvolutionOverride1
corner_lock="${TMPDIR:-/tmp}/jmcos-qemu-corner-$(id -u)"
if ! mkdir -m 700 "$corner_lock" 2>/dev/null; then
    exec "$@"
fi

corner_backup="$corner_lock/previous.plist"
corner_changed=false
reset_pid=

restore_corner() {
    if [ "$corner_changed" = true ]; then
        if [ -s "$corner_backup" ]; then
            saved_corner=$(cat "$corner_backup") || return 1
            defaults write -g "$corner_key" "$saved_corner" || return 1
        elif defaults read-type -g "$corner_key" >/dev/null 2>&1; then
            defaults delete -g "$corner_key" || return 1
        fi
    fi
    rm -f "$corner_backup" || return 1
    rmdir "$corner_lock"
}

cleanup() {
    status=$?
    trap - EXIT
    trap '' HUP INT TERM
    if [ -n "$reset_pid" ]; then
        if [ "$(jobs -p)" = "$reset_pid" ]; then
            kill "$reset_pid" 2>/dev/null || :
        fi
        if wait "$reset_pid" 2>/dev/null; then
            exit "$status"
        fi
    fi
    if ! restore_corner; then
        printf 'Could not restore %s. Recovery data is in %s.\n' "$corner_key" "$corner_lock" >&2
        exit 1
    fi
    exit "$status"
}

trap cleanup EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

if defaults read-type -g "$corner_key" >/dev/null 2>&1; then
    defaults export -g - | plutil -extract "$corner_key" xml1 -o "$corner_backup" -
else
    : > "$corner_backup"
fi

corner_changed=true
defaults write -g "$corner_key" -float 0.01
(
    sleep 2
    trap '' HUP INT TERM
    restore_corner
) &
reset_pid=$!

"$@"
