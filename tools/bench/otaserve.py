"""Serve firmware images for the boards' OTA pull (FWOTA; src/app/FirmwareOta.h).

Copies the built images (PlatformIO env -> <name>.bin) into a folder and serves it over HTTP on this PC's LAN
address (bound to that address only, not 0.0.0.0), then prints the command each board needs, with the OTA_TOKEN read
from include/wifi_secrets.h (review 12.0 M4). The boards join the WiFi in include/wifi_secrets.h and fetch the image
themselves:

  the Nodes, by radio:    python tools/bench/otaeach.py <port> --nodes R1,R2,... --url http://<this PC>:<port>/node.bin
                          one Node at a time: twelve WiFi joins at once reached 1 of 12 (2026-12-12), and a wrong image
                          then stops at the first Node
  a board on its USB:     OTA url=http://<this PC>:<port>/node.bin token=<t>    (analyzer.bin, emitter.bin likewise)

  python tools/bench/otaserve.py [--build-dir <PLATFORMIO_BUILD_DIR or .pio/build>] [--port 8070]
      [--env node=esp32dev-lr2 --env analyzer=esp32dev-lr2-analyzer --env emitter=esp32dev-lr2-emitter]
  python tools/bench/otaserve.py --dir <folder>          a folder of kept images, e.g. fallback.bin (copies nothing)
  python tools/bench/otaserve.py --check <image> ...     says which board each image is for; 1 when one is refused

Every node runs the stripboard RC2 image (esp32dev-lr2*) since 2026-12-07 (issue #102), and the firmware does not check
the board: a plain D-AMP image would drive GPIO 32, the lr2 mic's data line. So every image is read before it is served,
from --dir as well: it must hold the lr2 board's name (the BUILD banner, src/app/BoardConfig.h) or be the gateway's.
--allow-any-board serves another one anyway (a D-AMP or lr1 board on the bench) and offers it for that board's USB only.

Windows asks once whether Python may accept connections on the private network; allow it.
Each request is logged (which board fetched what), Ctrl+C stops the server. Only the images checked at the start are
served. `GET /done` answers how many went out whole (otaeach.py overlaps the boards on it). The images hold the WiFi
password in plain text: stop the server once the boards have updated.
"""
import argparse
import atexit
import functools
import http.server
import os
import re
import shutil
import socket
import sys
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


LR2, GATEWAY = "lr2", "gateway"


def image_kind(path):
    """LR2, GATEWAY or None (another board, or no firmware of ours), from the texts the image prints."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:1] != b"\xe9":  # the ESP32 image header's magic
        return None
    if b"lochraster_v2" in data:
        return LR2
    return GATEWAY if b"GATEWAY CMD:" in data else None


def images_in(folder):
    """{file name: kind} of the folder's .bin files."""
    return {f: image_kind(os.path.join(folder, f)) for f in sorted(os.listdir(folder)) if f.endswith(".bin")}


def refused(images):
    return [f for f, kind in images.items() if kind is None]


def commands(images, host, port, token):
    """What to run for each image. Never a `NET *` line: one Node at a time, and only a checked image by radio."""
    lines = []
    for f, kind in images.items():
        url = "http://%s:%d/%s" % (host, port, f)
        if kind is None:
            lines.append("%s is not an lr2 image: only for the board it was built for, on that board's USB:" % f)
        elif kind == GATEWAY:
            lines.append("%s is the gateway's image, on the gateway's USB:" % f)
        else:
            lines.append("%s, the Nodes by radio, one at a time:" % f)
            lines.append("  python tools/bench/otaeach.py <port> --nodes R1,R2,... --url " + url)
            lines.append("  or a board on its USB:")
        lines.append("  OTA url=%s token=%s" % (url, token))
    return lines


class Handler(http.server.SimpleHTTPRequestHandler):
    """Serves the checked images; GET /done answers how many went out whole, so otaeach.py can start the next board
    once the previous one has its image (its WiFi join is over) instead of after its reboot and confirm."""

    done = 0
    images = {}
    status = 0

    def send_response(self, code, message=None):
        self.status = code
        super().send_response(code, message)

    def do_GET(self):
        if self.path == "/done":
            body = str(Handler.done).encode()
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        if self.path.lstrip("/") not in Handler.images:
            self.send_error(404)
            return
        super().do_GET()
        if self.status == 200:
            Handler.done += 1  # copyfile returned: the whole file was written to the socket

    def do_HEAD(self):
        if self.path.lstrip("/") not in Handler.images:
            self.send_error(404)
            return
        super().do_HEAD()

    def log_message(self, fmt, *args):
        if self.path != "/done":
            super().log_message(fmt, *args)


def copy_builds(envs, build_dir):
    """The envs' images in a new folder, removed on a normal exit."""
    # Earlier runs that were killed (Stop-Process) left their copies: the images hold the WiFi password and the
    # OTA token in plain text (deep review L-F).
    for old in os.listdir(tempfile.gettempdir()):
        if old.startswith("otaserve_"):
            shutil.rmtree(os.path.join(tempfile.gettempdir(), old), ignore_errors=True)
    folder = tempfile.mkdtemp(prefix="otaserve_")
    atexit.register(shutil.rmtree, folder, True)
    for item in envs:
        name, env = item.split("=")
        src = os.path.join(build_dir, env, "firmware.bin")
        if not os.path.exists(src):
            raise SystemExit("otaserve: %s not built (%s missing)" % (env, src))
        shutil.copy(src, os.path.join(folder, name + ".bin"))
        print("%-9s <- %s (%d bytes)" % (name + ".bin", src, os.path.getsize(src)))
    return folder


def lan_address():
    probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    probe.connect(("192.0.2.1", 80))  # no packet is sent; picks the LAN interface's address
    host = probe.getsockname()[0]
    probe.close()
    return host


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", default=os.environ.get("PLATFORMIO_BUILD_DIR", ".pio/build"))
    ap.add_argument("--port", type=int, default=8070)
    ap.add_argument("--env", action="append", default=[],
                    help="name=pio_env (default: node=esp32dev-lr2)")
    ap.add_argument("--allow-any-board", action="store_true",
                    help="serve an image that is not an lr2 or gateway image too (one board on its USB)")
    ap.add_argument("--dir", help="serve this folder's images instead (copies nothing)")
    ap.add_argument("--check", nargs="+", metavar="IMAGE", help="say which board each image is for, serve nothing")
    a = ap.parse_args(argv)

    if a.check:
        kinds = {f: image_kind(f) for f in a.check}
        for f, kind in kinds.items():
            print("%s: %s" % (f, kind or "refused (not an lr2 or gateway image)"))
        return 1 if refused(kinds) else 0

    folder = a.dir or copy_builds(a.env or ["node=esp32dev-lr2"], a.build_dir)
    images = images_in(folder)
    if not images:
        raise SystemExit("otaserve: no .bin in %s" % folder)
    if refused(images) and not a.allow_any_board:
        raise SystemExit("otaserve: not an lr2 or gateway image: %s; every node runs esp32dev-lr2* (issue #102). "
                         "--allow-any-board if you mean it, for that one board" % ", ".join(refused(images)))
    host = lan_address()
    token = read_token(SECRETS)
    if token is None:
        print("otaserve: no OTA_TOKEN in %s; the boards refuse OTA without it (no_credentials / bad_token)"
              % os.path.normpath(SECRETS))
        token = "<OTA_TOKEN>"
    print("\n".join(commands(images, host, a.port, token)))
    Handler.images = images
    server = http.server.ThreadingHTTPServer((host, a.port), functools.partial(Handler, directory=folder))
    print("serving %s on %s:%d (Ctrl+C to stop; stop it once the boards have updated)" % (folder, host, a.port),
          flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
