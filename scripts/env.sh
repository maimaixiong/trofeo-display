#!/usr/bin/env bash
# Enter the Trofeo car-dashboard development or CAN test environment.
#
# dev  : load ESP-IDF and enter a shell in esp32/can_dashboard
# test : bring up the Kvaser/SocketCAN interface at 500 kbit/s and enter a shell
# sim  : like test, but run tools/can_obd_sim.py in the foreground
# tmux : open both environments in one tmux session
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
SCRIPT_PATH="$SCRIPT_DIR/$(basename -- "${BASH_SOURCE[0]}")"
IDF_ROOT="${IDF_ROOT:-$HOME/esp/esp-idf}"
CAN_IFACE="${CAN_IFACE:-can0}"
CAN_BITRATE="${CAN_BITRATE:-500000}"
TMUX_SESSION="${TROFEO_TMUX_SESSION:-trofeo-car}"

usage() {
    cat <<'EOF'
Usage: ./scripts/env.sh <mode> [command ...]

Modes:
  dev   Source ESP-IDF v5.5.2 and enter a shell in esp32/can_dashboard.
  test  Bring up CAN at 500 kbit/s, verify can-utils, and enter a shell in
        the repository root. The test commands are printed at startup.
  sim   Like test, but run tools/can_obd_sim.py in the foreground.
        Remaining arguments are passed to the simulator, e.g.
          ./scripts/env.sh sim --speed 6
  tmux  Create one tmux session with a dev window and a test window.

If a command is given after the mode, it is executed in that environment
instead of starting an interactive shell, for example:
  ./scripts/env.sh dev idf.py build
  ./scripts/env.sh test ip -details link show can0
  ./scripts/env.sh dev bash -c 'echo "$IDF_PATH"'

Environment overrides:
  IDF_ROOT    ESP-IDF checkout (default: ~/esp/esp-idf)
  CAN_IFACE   SocketCAN interface (default: can0)
  CAN_BITRATE CAN bitrate (default: 500000)
EOF
}

die() {
    echo "env.sh: $*" >&2
    exit 1
}

as_root() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    else
        sudo "$@"
    fi
}

enter_or_run() {
    if [ "$#" -gt 0 ]; then
        exec "$@"
    fi
    exec "${SHELL:-/bin/bash}"
}

setup_dev() {
    [ -f "$IDF_ROOT/export.sh" ] || die "ESP-IDF export.sh not found under $IDF_ROOT; set IDF_ROOT or install ESP-IDF v5.5.2"
    export IDF_ROOT
    # shellcheck disable=SC1091
    source "$IDF_ROOT/export.sh" >/dev/null
    cd "$REPO_ROOT/esp32/can_dashboard"
    local version
    version="$("$IDF_PYTHON_ENV_PATH/bin/python" "$IDF_ROOT/tools/idf.py" --version 2>/dev/null | tail -n 1 || true)"
    echo "ESP-IDF development environment${version:+: $version}"
    echo "  project: $REPO_ROOT/esp32/can_dashboard"
    echo "  build:   idf.py build"
    echo "  flash:   idf.py -p /dev/ttyACM0 flash"
}

setup_test() {
    command -v ip >/dev/null 2>&1 || die "ip command not found"
    ip link show dev "$CAN_IFACE" >/dev/null 2>&1 || die "CAN interface $CAN_IFACE not found (is the Kvaser connected?)"

    local details
    details="$(ip -details link show dev "$CAN_IFACE")"
    if ! grep -q "bitrate $CAN_BITRATE" <<<"$details" || ! grep -q "state UP" <<<"$details"; then
        echo "Configuring $CAN_IFACE at $CAN_BITRATE bit/s (may ask for sudo)..."
        if grep -q "state UP" <<<"$details"; then
            as_root ip link set dev "$CAN_IFACE" down
        fi
        as_root ip link set dev "$CAN_IFACE" type can bitrate "$CAN_BITRATE"
        as_root ip link set dev "$CAN_IFACE" up
        details="$(ip -details link show dev "$CAN_IFACE")"
    fi

    grep -q "state UP" <<<"$details" || die "$CAN_IFACE did not come up"
    grep -q "bitrate $CAN_BITRATE" <<<"$details" || die "$CAN_IFACE is not running at $CAN_BITRATE bit/s"

    export CAN_IFACE CAN_BITRATE
    cd "$REPO_ROOT"

    if ! command -v candump >/dev/null 2>&1; then
        echo "Note: candump/cansend not found. Install can-utils (AUR: yay -S can-utils)." >&2
    fi

    echo "CAN test environment"
    echo "  interface: $CAN_IFACE ($CAN_BITRATE bit/s, UP)"
    echo "  simulator: python3 tools/can_obd_sim.py $CAN_IFACE"
    echo "  monitor:   candump -tz $CAN_IFACE"
    echo "  request:   cansend $CAN_IFACE 7DF#02010C0000000000"
}

setup_sim() {
    if pgrep -f 'python[0-9.]* .*tools/can_obd_sim.py' >/dev/null 2>&1; then
        die "an OBD simulator is already running"
    fi
    setup_test
    exec python3 "$REPO_ROOT/tools/can_obd_sim.py" "$CAN_IFACE" "$@"
}

attach_tmux() {
    if [ -n "${TMUX:-}" ]; then
        tmux switch-client -t "$TMUX_SESSION"
    elif [ -t 0 ] && [ -t 1 ]; then
        exec tmux attach -t "$TMUX_SESSION"
    else
        echo "Attach with: tmux attach -t $TMUX_SESSION"
    fi
}

setup_tmux() {
    command -v tmux >/dev/null 2>&1 || die "tmux is not installed"
    if tmux has-session -t "$TMUX_SESSION" 2>/dev/null; then
        echo "tmux session '$TMUX_SESSION' already exists"
        attach_tmux
        return
    fi

    local dev_cmd test_cmd
    dev_cmd="$(printf '%q dev' "$SCRIPT_PATH")"
    test_cmd="$(printf '%q test' "$SCRIPT_PATH")"
    tmux new-session -d -s "$TMUX_SESSION" -n dev "$dev_cmd"
    tmux new-window -t "$TMUX_SESSION" -n test "$test_cmd"
    tmux select-window -t "$TMUX_SESSION:dev"
    echo "tmux session ready: $TMUX_SESSION (windows: dev, test)"
    attach_tmux
}

MODE="${1:-}"
[ "$#" -gt 0 ] && shift

case "$MODE" in
    dev)
        setup_dev
        enter_or_run "$@"
        ;;
    test)
        setup_test
        enter_or_run "$@"
        ;;
    sim)
        setup_sim "$@"
        ;;
    tmux)
        setup_tmux
        ;;
    -h|--help|help)
        usage
        ;;
    "")
        usage >&2
        exit 2
        ;;
    *)
        echo "env.sh: unknown mode '$MODE'" >&2
        usage >&2
        exit 2
        ;;
esac
