"""OTA the Nodes one at a time by radio, each checked by its build in NET PING (src/app/FirmwareOta.h).

`NET * OTA` makes every Node join the WiFi at the same moment. On the travelling router (RUT955) in the tryout room
that failed on 11 of 12 (`OTA wifi not_joined`, `result=wifi_timeout`); one at a time all 12 updated, about 38 s
each (2026-12-12, bench/sessions/2026-12-11-room-reach/notes.md). This sends `NET <node> OTA url=... token=...` to
one Node, waits until it answers NET PING with a build other than the one it had (or the one given with --build)
or, with the same build (another mode's image from the same commit, e.g. the echo shell), with an uptime that
restarted after the command, then goes on to the next. The token comes from include/wifi_secrets.h, as in otaserve.py, and is never printed.

  python tools/bench/otaserve.py                         (in another terminal; it prints the url)
  python tools/bench/otaeach.py COM14 --nodes R1,R2,R3 --url http://<pc>:8070/node.bin [--build <sha>]

The port is a USB Node or the gateway. Stop otaserve once every Node reports its new build: the image holds the
WiFi password.
"""
import argparse
import os
import re
import sys
import time

import serial

SECRETS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "include", "wifi_secrets.h")


def read_token(path):
    """OTA_TOKEN from the git-ignored secrets header, or None."""
    try:
        with open(path, encoding="utf-8") as f:
            m = re.search(r'^\s*#define\s+OTA_TOKEN\s+"([^"]*)"', f.read(), re.M)
    except OSError:
        return None
    return m.group(1) if m else None


def hide(line):
    return re.sub(r"token=\S+", "token=<hidden>", line)


ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("--nodes", required=True, help="comma-separated, e.g. R1,R2,R3")
ap.add_argument("--url", required=True, help="the image url otaserve prints, e.g. http://<pc>:8070/node.bin")
ap.add_argument("--build", help="the build the new image reports; default: any build other than the Node's own")
ap.add_argument("--timeout", type=float, default=200, help="seconds per Node (default 200)")
a = ap.parse_args()

token = read_token(SECRETS)
if not token:
    sys.exit("no OTA_TOKEN in include/wifi_secrets.h")

s = serial.Serial()
s.port, s.baudrate, s.timeout = a.port, 115200, 0.1
s.dtr = False
s.rts = False
s.open()


def updated(before, now, since_s):
    """The new image runs: the build asked for, another build, or the same build rebooted after the command."""
    if not now:
        return False
    if a.build:
        return now[0] == a.build
    return now[0] != before[0] or now[1] < since_s


def ping(node):
    """(build, uptime_s) from NET PING by radio, or None."""
    s.reset_input_buffer()
    s.write(("NET %s NET PING\n" % node).encode())
    time.sleep(1.5)
    m = re.search(r"node=%s .*?build=(\S+).*?uptime_s=(\d+)" % node, s.read(65536).decode(errors="replace"))
    return (m.group(1), int(m.group(2))) if m else None


failed = []
for node in a.nodes.split(","):
    before = None
    for _ in range(3):
        before = ping(node)
        if before:
            break
    if not before:
        print("%-4s no answer to NET PING, skipped" % node, flush=True)
        failed.append(node)
        continue
    t0 = time.time()
    s.reset_input_buffer()
    s.write(("NET %s OTA url=%s token=%s\n" % (node, a.url, token)).encode())
    # First NET PING 10 s after the command, then every 3 s: a Node is back about 12 s after its download started
    # (2026-12-12, the server's request times); a ping to a Node still on the WiFi channel is lost, not harmful.
    buf, result, now, next_ping = "", None, None, t0 + 10
    while time.time() - t0 < a.timeout:
        buf += s.read(65536).decode(errors="replace")
        m = re.search(r"from=%s .*OTA result=(\S+)" % node, buf)
        if m:
            result = m.group(1)
            if result != "ok":
                break
        if time.time() >= next_ping:
            now = ping(node)
            next_ping = time.time() + 3
            if updated(before, now, time.time() - t0):
                break
    for line in buf.splitlines():
        if "from=%s " % node in line and "OTA" in line:
            print("     " + hide(line).split("part=0 ", 1)[-1], flush=True)
    done = updated(before, now, time.time() - t0)
    print("%-4s %s  %s -> %s  after %.0f s%s" % (node, "updated" if done else "NOT updated", before[0],
                                                now[0] if now else "?", time.time() - t0,
                                                "  result=" + result if result else ""), flush=True)
    if not done:
        failed.append(node)
s.close()
print("not updated: " + ",".join(failed) if failed else "all updated; check again after 60 s of uptime (rollback)")
