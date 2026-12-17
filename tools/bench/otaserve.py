"""Serve firmware images for the boards' OTA pull (step 11d, FWOTA; src/app/FirmwareOta.h).

Copies the built images (PlatformIO env -> <name>.bin) into a folder and serves it over HTTP on this PC's LAN
address (bound to that address only, not 0.0.0.0), then prints the full command each board needs, with the
OTA_TOKEN read from include/wifi_secrets.h (review 12.0 M4). The boards join the WiFi in include/wifi_secrets.h and
fetch the image themselves:

  on a USB Node:     NET * OTA url=http://<this PC>:<port>/node.bin token=<t>   (every other Node, by radio)
                     OTA url=http://<this PC>:<port>/node.bin token=<t>         (the USB Node itself)
  on the Analyzer:   OTA url=http://<this PC>:<port>/analyzer.bin token=<t>
  on the Emitter:    OTA url=http://<this PC>:<port>/emitter.bin token=<t>      (its USB port)

  python tools/bench/otaserve.py [--build-dir <PLATFORMIO_BUILD_DIR or .pio/build>] [--port 8070]
      [--env node=esp32dev-lr2 --env analyzer=esp32dev-lr2-analyzer --env emitter=esp32dev-lr2-emitter]

Every node runs the stripboard RC2 image (esp32dev-lr2*) since 2026-12-07 (issue #102), so only lr2 images and the
gateway's are served: a plain D-AMP image sent by `NET * OTA` would drive GPIO 32, the lr2 mic's data line, on every
board at once. --allow-any-board serves another env anyway (a D-AMP or lr1 board on the bench, one at a time).

Windows asks once whether Python may accept connections on the private network; allow it.
Each request is logged (which board fetched what), Ctrl+C stops the server. `GET /done` answers how many images
went out whole (otaeach.py overlaps the boards on it). The images hold the WiFi password in
plain text: stop the server once the boards have updated.
"""
import argparse
import functools
import http.server
import os
import re
import shutil
import socket
import tempfile

SECRETS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "include", "wifi_secrets.h")


def read_token(path):
    """OTA_TOKEN from the git-ignored secrets header, or None."""
    try:
        with open(path, encoding="utf-8") as f:
            m = re.search(r'^\s*#define\s+OTA_TOKEN\s+"([^"]*)"', f.read(), re.M)
    except OSError:
        return None
    return m.group(1) if m else None


ap = argparse.ArgumentParser()
ap.add_argument("--build-dir", default=os.environ.get("PLATFORMIO_BUILD_DIR", ".pio/build"))
ap.add_argument("--port", type=int, default=8070)
ap.add_argument("--env", action="append", default=[],
                help="name=pio_env (default: node=esp32dev-lr2)")
ap.add_argument("--allow-any-board", action="store_true",
                help="serve an env that is not an lr2 or gateway image (never with NET * OTA on the lr2 nodes)")
ap.add_argument("--dir", help="serve this folder instead (copies nothing)")
a = ap.parse_args()

envs = a.env or ["node=esp32dev-lr2"]
for item in envs:
    env = item.split("=")[-1]
    if not (env.startswith("esp32dev-lr2") or env == "esp32dev-gateway") and not a.allow_any_board:
        raise SystemExit("otaserve: %s is not an lr2 image; every node runs esp32dev-lr2* (issue #102). "
                         "--allow-any-board if you mean it, and then never NET * OTA" % env)
if not a.dir:
    # Earlier runs that were killed (Stop-Process) left their copies: the images hold the WiFi password and the
    # OTA token in plain text (deep review L-F). Remove them, and this run's folder on a normal exit.
    for old in os.listdir(tempfile.gettempdir()):
        if old.startswith("otaserve_"):
            shutil.rmtree(os.path.join(tempfile.gettempdir(), old), ignore_errors=True)
serve_dir = a.dir or tempfile.mkdtemp(prefix="otaserve_")
if not a.dir:
    import atexit

    atexit.register(shutil.rmtree, serve_dir, True)
    for item in envs:
        name, env = item.split("=")
        src = os.path.join(a.build_dir, env, "firmware.bin")
        if not os.path.exists(src):
            raise SystemExit("otaserve: %s not built (%s missing)" % (env, src))
        shutil.copy(src, os.path.join(serve_dir, name + ".bin"))
        print("%-9s <- %s (%d bytes)" % (name + ".bin", src, os.path.getsize(src)))

probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
probe.connect(("192.0.2.1", 80))  # no packet is sent; picks the LAN interface's address
host = probe.getsockname()[0]
probe.close()
token = read_token(SECRETS)
if token is None:
    print("otaserve: no OTA_TOKEN in %s; the boards refuse OTA without it (no_credentials / bad_token)"
          % os.path.normpath(SECRETS))
    token = "<OTA_TOKEN>"
for f in sorted(os.listdir(serve_dir)):
    cmd = "OTA url=http://%s:%d/%s token=%s" % (host, a.port, f, token)
    if f == "node.bin":
        print("NET * " + cmd)
    print(cmd)

class Handler(http.server.SimpleHTTPRequestHandler):
    """Serves the folder; GET /done answers how many images went out whole, so otaeach.py can start the next board
    once the previous one has its image (its WiFi join is over) instead of after its reboot and confirm."""

    done = 0

    def do_GET(self):
        if self.path == "/done":
            body = str(Handler.done).encode()
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        super().do_GET()
        if self.path.endswith(".bin"):
            Handler.done += 1  # copyfile returned: the whole file was written to the socket

    def log_message(self, fmt, *args):
        if self.path != "/done":
            super().log_message(fmt, *args)


handler = functools.partial(Handler, directory=serve_dir)
server = http.server.ThreadingHTTPServer((host, a.port), handler)
print("serving %s on %s:%d (Ctrl+C to stop; stop it once the boards have updated)" % (serve_dir, host, a.port),
      flush=True)
try:
    server.serve_forever()
except KeyboardInterrupt:
    pass
