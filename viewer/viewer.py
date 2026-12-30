"""Emotion_Share viewer: watch both lamps from the PC. It only reads.

python viewer.py --endpoint xxxx-ats.iot.ap-south-1.amazonaws.com \
                 --cert pc-certificate.pem.crt --key pc-private.pem.key
"""
import argparse
import json
import queue
import re
import time
import tkinter as tk
from pathlib import Path

import paho.mqtt.client as mqtt

THING = "emotion_share"
SHADOW = f"$aws/things/{THING}/shadow"
PING = f"{THING}/ping"
OFFLINE_AFTER = 15  # seconds, 3 missed pings


class Viewer:
    def __init__(self, root, args):
        self.root = root
        self.events = queue.Queue()  # MQTT thread -> window
        self.boards = {}  # id -> time of the last ping
        self.version = 0

        root.title("Emotion_Share viewer")
        root.geometry("640x520")
        self.status = tk.Label(root, text="Connecting to AWS IoT...", anchor="w", padx=8, pady=4)
        self.status.pack(fill="x")
        self.lamp = tk.Label(root, text="no emotion yet", bg="black", fg="white",
                             font=("Arial", 28, "bold"), height=3)
        self.lamp.pack(fill="x")
        self.online = tk.Label(root, text="No boards seen yet", anchor="w", justify="left",
                               padx=8, pady=6)
        self.online.pack(fill="x")
        self.log = tk.Text(root, font=("Consolas", 10), state="disabled", wrap="word")
        self.log.pack(fill="both", expand=True)

        # The AWS policy for the PC only accepts this client ID.
        self.client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="emotion-pc")
        self.client.tls_set(ca_certs=args.ca, certfile=args.cert, keyfile=args.key)
        self.client.on_connect = self.on_connect
        self.client.on_disconnect = lambda c, u, f, reason, p: self.events.put(
            ("status", f"Disconnected ({reason}), retrying..."))
        self.client.on_message = lambda c, u, m: self.events.put(("message", m.topic, m.payload))
        self.client.connect_async(args.endpoint, args.port)
        self.client.loop_start()
        self.tick()

    # Runs in the MQTT thread: must not touch the window.
    def on_connect(self, client, userdata, flags, reason, properties):
        if reason.is_failure:
            self.events.put(("status", f"AWS refused the connection: {reason}"))
            return
        self.events.put(("status", "Connected to AWS IoT"))
        client.subscribe([(PING, 0), (f"{SHADOW}/get/accepted", 0),
                          (f"{SHADOW}/update/accepted", 0)])
        client.publish(f"{SHADOW}/get", "{}")

    def tick(self):
        while not self.events.empty():
            kind, *data = self.events.get()
            if kind == "status":
                self.status.config(text=data[0])
                self.write(data[0])
            else:
                self.on_message(*data)
        now = time.monotonic()
        if self.boards:
            self.online.config(text="\n".join(
                f"{board}: {'online' if now - seen <= OFFLINE_AFTER else 'OFFLINE'}"
                f" (last ping {now - seen:.0f} s ago)"
                for board, seen in sorted(self.boards.items())))
        self.root.after(200, self.tick)

    def on_message(self, topic, payload):
        try:
            doc = json.loads(payload)
            if topic == PING:
                board = str(doc["id"])
                self.boards[board] = time.monotonic()
                self.write(f"ping     {board}  shows '{doc.get('emotion')}'")
                return
            state = doc["state"]["desired"]
            name, color, version = str(state["emotion"]), str(state["color"]), int(doc["version"])
        except (ValueError, KeyError, TypeError):
            self.write(f"unknown  {topic}: {payload[:200]!r}")
            return
        if version <= self.version or not re.fullmatch(r"[0-9a-fA-F]{6}", color):
            return
        self.version = version
        light = sum(int(color[i:i + 2], 16) * w for i, w in ((0, .3), (2, .59), (4, .11)))
        self.lamp.config(text=name, bg=f"#{color}", fg="black" if light > 120 else "white")
        self.write(f"EMOTION  '{name}' chosen by {state.get('by', '?')} (version {version})")

    def write(self, line):
        self.log.config(state="normal")
        self.log.insert("end", f"{time.strftime('%H:%M:%S')}  {line}\n")
        if int(self.log.index("end-1c").split(".")[0]) > 1000:
            self.log.delete("1.0", "2.0")
        self.log.see("end")
        self.log.config(state="disabled")


def main():
    p = argparse.ArgumentParser(description="Watch the Emotion_Share lamps")
    p.add_argument("--endpoint", required=True, help="xxxx-ats.iot.<region>.amazonaws.com")
    p.add_argument("--cert", required=True, help="PC certificate (.pem.crt)")
    p.add_argument("--key", required=True, help="PC private key (.pem.key)")
    p.add_argument("--ca", default=str(Path(__file__).with_name("AmazonRootCA1.pem")))
    p.add_argument("--port", type=int, default=8883)
    args = p.parse_args()
    for path in (args.cert, args.key, args.ca):
        if not Path(path).is_file():
            p.error(f"file not found: {path}")
    root = tk.Tk()
    viewer = Viewer(root, args)
    root.mainloop()
    viewer.client.loop_stop()


if __name__ == "__main__":
    main()
