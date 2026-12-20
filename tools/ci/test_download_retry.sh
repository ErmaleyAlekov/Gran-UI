#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
. "$root/tools/release/lib/download_retry.sh"
. "$root/tools/release/lib/release_common.sh"

work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
mkdir "$work/bin" "$work/beresta"

# Подменяем только внешние команды; тест не обращается к сети и не ставит пакеты.
# Mock only external commands; this test neither accesses the network nor installs packages.
cat > "$work/bin/mock" <<'MOCK'
#!/usr/bin/env bash
set -eu
record() {
    local name="$1"
    count=0
    if [ -f "$MOCK_STATE/$name" ]; then count="$(cat "$MOCK_STATE/$name")"; fi
    count=$((count + 1))
    printf '%s\n' "$count" > "$MOCK_STATE/$name"
    printf '%s\n' "$name" >> "$MOCK_STATE/events"
}
case "${0##*/}" in
    sleep) printf '%s\n' "$1" >> "$MOCK_STATE/pauses" ;;
    timeout)
        [ "$1" = -k ] && [ "$2" = 10s ]
        case "$3" in 3m|5m|8m) ;; *) exit 99 ;; esac
        shift 3
        if [ "$MOCK_UPDATE_TIMEOUT" = 1 ]; then
            case " $* " in *' update '*) record update; exit 124 ;; esac
        fi
        exec "$@" ;;
    id) [ "$1" = -u ]; printf '%s\n' "$MOCK_UID" ;;
    sudo)
        printf '%s\n' "$1" >> "$MOCK_STATE/sudo-commands"
        exec "$@" ;;
    docker)
        [ "$1" = pull ]
        record pull
        if [ "$count" -le "$MOCK_PULL_FAILS" ]; then exit 125; fi ;;
    apt-get)
        [ "${LC_ALL:-}" = C ]
        case " $* " in
            *' --allow-unauthenticated '*|*Verify-Peer=false*|*AllowInsecureRepositories*) exit 99 ;;
        esac
        case " $* " in
            *' -o Acquire::Retries=0 '*) ;;
            *) exit 99 ;;
        esac
        case " $* " in
            *' update '*)
                case " $* " in *' -o APT::Update::Error-Mode=any '*) ;; *) exit 99 ;; esac
                record update
                if [ "$count" -le "$MOCK_UPDATE_FAILS" ]; then
                    case "$MOCK_UPDATE_MODE" in
                        soft) echo 'W: Some index files failed to download. They have been ignored, or old ones used instead.' ;;
                        signature) echo 'W: GPG error: signature verification failed' ;;
                        *) echo 'E: Failed to fetch metadata: TLS handshake timeout'; exit 100 ;;
                    esac
                fi ;;
            *' --download-only '*)
                [ "${LC_ALL:-}" = C ]
                record download
                if [ "$count" -le "$MOCK_DOWNLOAD_FAILS" ]; then exit 100; fi ;;
            *' --no-download '*)
                record install
                exit "$MOCK_INSTALL_EXIT" ;;
            *) exit 99 ;;
        esac ;;
    g++)
        case "$1" in
            --version) echo "g++ mock $MOCK_GCC_VERSION" ;;
            -dumpversion) echo "$MOCK_GCC_VERSION" ;;
            *) exit 99 ;;
        esac ;;
    make)
        case " $* " in
            *' bin/libberesta.a '*) stage=beresta ;;
            *' platform '*) stage=platform ;;
            *' all bindings '*) stage=build ;;
            *' test '*) stage=test ;;
            *) exit 99 ;;
        esac
        record "$stage"
        if [ "$stage" = "$MOCK_MAKE_FAIL" ]; then exit 42; fi ;;
    *) exit 99 ;;
esac
MOCK
chmod +x "$work/bin/mock"
for command in sleep timeout id sudo docker apt-get g++ make; do
    ln -s mock "$work/bin/$command"
done
export PATH="$work/bin:$PATH"
export GRAN_RETRY_APT_DOWNLOADS=1 GRAN_EXPECT_GCC_MAJOR=8

new_case() {
    MOCK_STATE="$(mktemp -d "$work/case.XXXXXX")"
    export MOCK_STATE MOCK_PULL_FAILS=0 MOCK_UPDATE_FAILS=0 MOCK_UPDATE_MODE=hard MOCK_UPDATE_TIMEOUT=0 MOCK_UID=0
    export MOCK_DOWNLOAD_FAILS=0 MOCK_INSTALL_EXIT=0 MOCK_GCC_VERSION=8.3.0 MOCK_MAKE_FAIL=none
}

expect_status() {
    local expected="$1" actual=0
    shift
    "$@" || actual=$?
    if [ "$actual" != "$expected" ]; then
        printf 'Expected exit %s, got %s\n' "$expected" "$actual" >&2
        return 1
    fi
}

expect_log() {
    local name="$1" expected="$2" actual=""
    if [ -f "$MOCK_STATE/$name" ]; then actual="$(cat "$MOCK_STATE/$name")"; fi
    if [ "$actual" != "$expected" ]; then
        printf 'Unexpected %s: expected [%s], got [%s]\n' "$name" "$expected" "$actual" >&2
        return 1
    fi
}

# Docker pull: временный транспортный сбой преодолевается, постоянный — завершает стадию.
# Docker pull: recover transient transport failure, fail on exhaustion with the last status.
new_case
export MOCK_PULL_FAILS=2
expect_status 0 retry_download "Docker image" timeout -k 10s 5m docker pull mock-image
expect_log events $'pull\npull\npull'
expect_log pauses $'15\n30'
new_case
export MOCK_PULL_FAILS=3
expect_status 125 retry_download "Docker image" timeout -k 10s 5m docker pull mock-image
expect_log events $'pull\npull\npull'
expect_log pauses $'15\n30'

# Ошибка индексов APT возможна при коде 0; пакеты скачиваются до единственной установки.
# APT metadata can fail with exit 0; packages are downloaded before a single install.
new_case
export MOCK_UPDATE_FAILS=1 MOCK_UPDATE_MODE=soft MOCK_DOWNLOAD_FAILS=1
expect_status 0 apt_install g++
expect_log events $'update\nupdate\ndownload\ndownload\ninstall'
expect_log pauses $'15\n15'
new_case
export MOCK_UPDATE_FAILS=2
expect_status 0 apt_install g++
expect_log events $'update\nupdate\nupdate\ndownload\ninstall'
expect_log pauses $'15\n30'
new_case
export MOCK_UPDATE_FAILS=3
expect_status 100 apt_install g++
expect_log events $'update\nupdate\nupdate'
expect_log pauses $'15\n30'
new_case
export MOCK_UPDATE_TIMEOUT=1
expect_status 124 apt_install g++
expect_log events $'update\nupdate\nupdate'
expect_log pauses $'15\n30'
new_case
export MOCK_UPDATE_FAILS=3 MOCK_UPDATE_MODE=soft
expect_status 1 apt_install g++
expect_log events $'update\nupdate\nupdate'
expect_log pauses $'15\n30'
new_case
export MOCK_UPDATE_FAILS=3 MOCK_UPDATE_MODE=signature
expect_status 1 apt_install g++
expect_log events $'update\nupdate\nupdate'
expect_log pauses $'15\n30'
new_case
export MOCK_DOWNLOAD_FAILS=3
expect_status 100 apt_install g++
expect_log events $'update\ndownload\ndownload\ndownload'
expect_log pauses $'15\n30'
new_case
export MOCK_UID=1000
expect_status 0 apt_install g++
expect_log events $'update\ndownload\ninstall'
expect_log sudo-commands $'timeout\ntimeout\nenv'
expect_log pauses ''
new_case
export MOCK_INSTALL_EXIT=42
expect_status 42 apt_install g++
expect_log events $'update\ndownload\ninstall'
expect_log pauses ''

# Штатная сборка отклоняет другой GCC и не повторяет сборку или тесты при ошибке.
# The actual build entry point must reject a different GCC and must not retry failed tests.
new_case
export MOCK_GCC_VERSION=9.3.0
expect_status 1 bash "$root/tools/release/build_linux.sh" "$work/beresta" "$work/wrong-gcc"
expect_log events $'update\ndownload\ninstall'
[ ! -e "$work/wrong-gcc" ]
new_case
export MOCK_MAKE_FAIL=build
expect_status 42 bash "$root/tools/release/build_linux.sh" "$work/beresta" "$work/failed-build"
expect_log events $'update\ndownload\ninstall\nberesta\nplatform\nbuild'
[ ! -e "$work/failed-build" ]
new_case
export MOCK_MAKE_FAIL=test
expect_status 42 bash "$root/tools/release/build_linux.sh" "$work/beresta" "$work/failed-test"
expect_log events $'update\ndownload\ninstall\nberesta\nplatform\nbuild\ntest'
[ ! -e "$work/failed-test" ]
printf 'Download retry tests passed\n'
