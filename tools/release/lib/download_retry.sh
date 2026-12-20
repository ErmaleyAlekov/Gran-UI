#!/usr/bin/env bash

# Ограниченные повторы только сетевых стадий / Bounded retries for download stages only.
retry_download() {
    local label="$1" attempt status delay
    shift
    for attempt in 1 2 3; do
        printf '%s: attempt %s/3\n' "$label" "$attempt" >&2
        if "$@"; then
            printf '%s: completed on attempt %s/3\n' "$label" "$attempt" >&2
            return 0
        else
            status=$?
        fi
        printf '%s: attempt %s/3 failed (exit %s)\n' "$label" "$attempt" "$status" >&2
        if [ "$attempt" -lt 3 ]; then
            delay=$((attempt * 15))
            printf '%s: retry in %s s\n' "$label" "$delay" >&2
            sleep "$delay" || return "$?"
        fi
    done
    printf '%s: download failed after 3 attempts\n' "$label" >&2
    return "$status"
}

# Старый APT может вернуть 0 при ошибке загрузки индекса, используя старые списки.
# Older APT may return 0 after an index download error, using cached lists.
apt_update_strict() (
    local log status
    log="$(mktemp)" || exit "$?"
    trap 'rm -f -- "$log"' EXIT
    set -o pipefail
    "$@" 2>&1 | tee "$log" || exit "$?"
    if grep -Eq -e '^(Err[: ]|E:)' \
        -e '^W: (Failed to fetch|Some index files failed to download|GPG error)' \
        -e '^W: (An error occurred during the signature verification|The repository .* is not signed)' "$log"; then
        printf 'APT metadata update reported an error despite exit 0\n' >&2
        exit 1
    else
        status=$?
        [ "$status" -eq 1 ] || exit "$status"
    fi
)
