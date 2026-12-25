#!/usr/bin/env bash
# Run idf.py with the ESP-IDF environment loaded, so a new shell does not need
# the user to remember `source export.sh` first.
set -euo pipefail

IDF_ROOT="${IDF_ROOT:-$HOME/esp/esp-idf}"
if [ ! -f "$IDF_ROOT/export.sh" ]; then
    echo "ESP-IDF export.sh not found under $IDF_ROOT" >&2
    echo "Set IDF_ROOT=/path/to/esp-idf or clone ESP-IDF v5.5.2 there." >&2
    exit 1
fi

source "$IDF_ROOT/export.sh" >/dev/null
exec "$IDF_PYTHON_ENV_PATH/bin/python" "$IDF_ROOT/tools/idf.py" "$@"
