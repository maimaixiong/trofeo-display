#!/usr/bin/env bash
# Bring the Kvaser/SocketCAN bench interface up at the car's 500 kbit/s rate.
set -euo pipefail

CAN_IFACE="${CAN_IFACE:-can0}"

sudo ip link set "$CAN_IFACE" down
sudo ip link set "$CAN_IFACE" type can bitrate 500000
sudo ip link set "$CAN_IFACE" up
