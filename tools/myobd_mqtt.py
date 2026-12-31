#!/usr/bin/env python3
"""myOBD MQTT remote CLI.

Talk to the myOBD ESP32 gateway over MQTT for remote OBD/CAN debugging.

Examples:
  export MQTT_PASSWORD=...
  python3 tools/myobd_mqtt.py status
  python3 tools/myobd_mqtt.py online
  python3 tools/myobd_mqtt.py watch
  python3 tools/myobd_mqtt.py send 7DF#02010C0000000000
  python3 tools/myobd_mqtt.py obd 01 0C
  python3 tools/myobd_mqtt.py dtc
  python3 tools/myobd_mqtt.py dtc-clear
  python3 tools/myobd_mqtt.py vin
  python3 tools/myobd_mqtt.py did F190
  python3 tools/myobd_mqtt.py security 3

Options:
  --broker HOST   MQTT broker (default 47.116.130.107)
  --port PORT     MQTT port (default 62225)
  --user USER     MQTT username (default charger)
  --password P    MQTT password (or env MQTT_PASSWORD)
  --prefix P      topic prefix <base_topic>/<device_id> (default myobd/myobd)

Requires: pip install paho-mqtt
"""
import argparse
import json
import os
import sys
import time

import paho.mqtt.client as mqtt
from paho.mqtt.client import CallbackAPIVersion


def rc_int(rc):
    """Extract the integer result code from a paho v2 ReasonCode (or int)."""
    try:
        return int(rc)
    except Exception:
        return getattr(rc, "value", rc)


class Tool:
    def __init__(self, args):
        self.prefix = args.prefix
        self.rx = []
        self.connected = False
        self.client = mqtt.Client(
            CallbackAPIVersion.VERSION2,
            client_id="myobd-cli-%d" % int(time.time()),
        )
        if args.user:
            self.client.username_pw_set(args.user, args.password)
        self.client.on_connect = self._on_connect
        self.client.on_message = self._on_message
        self.client.connect(args.broker, args.port, 10)
        self.client.loop_start()

    def _on_connect(self, c, u, flags, rc, props):
        if rc_int(rc) == 0:
            self.connected = True
            c.subscribe(self.prefix + "/#", qos=1)

    def _on_message(self, c, u, msg):
        self.rx.append((msg.topic, msg.payload.decode("utf-8", "replace")))

    def wait_connected(self, timeout=10):
        t0 = time.time()
        while not self.connected and time.time() - t0 < timeout:
            time.sleep(0.05)
        if not self.connected:
            sys.exit("error: could not connect to the broker")

    def wait_for(self, suffix, timeout=10, start=0):
        t0 = time.time()
        while time.time() - t0 < timeout:
            for t, p in self.rx[start:]:
                if t.endswith(suffix):
                    return p
            time.sleep(0.05)
        return None

    def publish(self, suffix, payload=""):
        self.client.publish(self.prefix + suffix, payload, qos=1)

    def close(self):
        self.client.loop_stop()
        self.client.disconnect()


def main():
    ap = argparse.ArgumentParser(description="myOBD MQTT remote CLI")
    ap.add_argument("--broker", default="47.116.130.107")
    ap.add_argument("--port", type=int, default=62225)
    ap.add_argument("--user", default="charger")
    ap.add_argument("--password", default=os.environ.get("MQTT_PASSWORD", ""))
    ap.add_argument("--prefix", default="myobd/myobd")
    ap.add_argument(
        "command",
        choices=[
            "status", "online", "watch", "send", "obd", "dtc", "dtc-clear",
            "vin", "did", "security",
        ],
    )
    ap.add_argument("args", nargs="*")
    a = ap.parse_args()
    if a.user and not a.password:
        sys.exit("error: set MQTT_PASSWORD or pass --password")

    tool = Tool(a)
    tool.wait_connected()

    cmd = a.command
    if cmd == "status":
        p = tool.wait_for("/status", 10)
        print(p or "no status received")
    elif cmd == "online":
        p = tool.wait_for("/online", 10)
        print(p or "no online message")
    elif cmd == "watch":
        print("subscribed to %s/# (Ctrl+C to stop)" % a.prefix, flush=True)
        printed = 0
        try:
            while True:
                time.sleep(0.3)
                for t, p in tool.rx[printed:]:
                    print("%s: %s" % (t, p), flush=True)
                printed = len(tool.rx)
        except KeyboardInterrupt:
            pass
    elif cmd == "send":
        if not a.args:
            sys.exit("usage: send <can-frame>")
        tool.publish("/can/tx", a.args[0])
        print("sent %s" % a.args[0])
        time.sleep(0.5)
    else:
        n0 = len(tool.rx)
        if cmd == "obd":
            if len(a.args) < 2:
                sys.exit("usage: obd <service> <pid>")
            tool.publish(
                "/obd/req", json.dumps({"service": a.args[0], "pid": a.args[1]})
            )
            resp_suffix, timeout = "/obd/resp", 12
        elif cmd == "dtc":
            tool.publish("/dtc/req", "{}")
            resp_suffix, timeout = "/dtc/resp", 15
        elif cmd == "dtc-clear":
            tool.publish("/dtc/clear", "{}")
            resp_suffix, timeout = "/dtc/clear/resp", 15
        elif cmd == "vin":
            tool.publish("/vin/req", "{}")
            resp_suffix, timeout = "/vin/resp", 15
        elif cmd == "did":
            if not a.args:
                sys.exit("usage: did <did-hex>")
            tool.publish("/uds/did/req", json.dumps({"did": a.args[0]}))
            resp_suffix, timeout = "/uds/did/resp", 15
        else:  # security
            if not a.args:
                sys.exit("usage: security <level>")
            tool.publish("/uds/security/req", json.dumps({"level": int(a.args[0])}))
            resp_suffix, timeout = "/uds/security/resp", 15
        p = tool.wait_for(resp_suffix, timeout, start=n0)
        print(p or "no response (%s timeout)" % resp_suffix)

    tool.close()


if __name__ == "__main__":
    main()
