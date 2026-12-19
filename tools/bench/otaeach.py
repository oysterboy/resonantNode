"""OTA the Nodes one at a time by radio, each checked by its build in NET PING (src/app/FirmwareOta.h).

`NET * OTA` makes every Node join the WiFi at the same moment. On the travelling router (RUT955) in the tryout room
that failed on 11 of 12 (`OTA wifi not_joined`, `result=wifi_timeout`); one at a time all 12 updated, about 38 s
each (2026-12-12, bench/sessions/2026-12-11-room-reach/notes.md). This sends `NET <node> OTA url=... token=...` to
one Node and, by default, goes on to the next as soon as otaserve has sent that Node its image whole (GET /done; the
joins stay one at a time, the reboots and confirms overlap), checking every Node's new build at the end. With
--no-overlap (or an otaserve without /done) it waits until the Node answers NET PING with a build other than the one it had (or the one given with --build)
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
import urllib.request

import serial

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import netparams  # noqa: E402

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
ap.add_argument("--mute", action="store_true", help="mute each Node once it runs the new image")
ap.add_argument("--no-overlap", dest="overlap", action="store_false",
                help="wait for each Node to run its new image before the next (default: next once its image is sent)")
a = ap.parse_args()

done_url = a.url.rsplit("/", 1)[0] + "/done"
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


def mute(node):
    """A Node boots unmuted (output.silent is not stored): mute it once it runs the new image, confirmed by read-back
    (netparams: the reply must name output.silent, a late ok for another command does not count)."""
    if netparams.Link(s, radio=True, timeout=1.5).apply(node, {"output.silent": 1}, rounds=3):
        print("%-4s MUTE FAILED" % node, flush=True)
    else:
        print("%-4s muted" % node, flush=True)


def server_done():
    """Images otaserve has sent whole (GET /done), or None when the server has no counter (older otaserve)."""
    try:
        with urllib.request.urlopen(done_url, timeout=2) as r:
            return int(r.read().decode().strip())
    except (OSError, ValueError):
        return None


def report(node, before, now, t0, result, buf):
    for line in buf.splitlines():
        if "from=%s " % node in line and "OTA" in line:
            print("     " + hide(line).split("part=0 ", 1)[-1], flush=True)
    done = updated(before, now, time.time() - t0)
    print("%-4s %s  %s -> %s  after %.0f s%s" % (node, "updated" if done else "NOT updated", before[0],
                                                now[0] if now else "?", time.time() - t0,
                                                "  result=" + result if result else ""), flush=True)
    return done


failed = []
pending = []  # (node, before, t0, buf): image sent, not yet seen running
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
    sent_before = server_done() if a.overlap else None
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
        if sent_before is not None:
            # Overlap: once the server has sent this image whole, the Node's WiFi join is over (it flashes and
            # reboots on its own), so the next Node may join: the joins stay one at a time (simultaneous joins on
            # the room's router failed, 2026-12-12) and the rounds overlap.
            n = server_done()
            if n is not None and n > sent_before:
                pending.append((node, before, t0, buf))
                break
            time.sleep(0.5)
            continue
        if time.time() >= next_ping:
            now = ping(node)
            next_ping = time.time() + 3
            if updated(before, now, time.time() - t0):
                break
    if pending and pending[-1][0] == node:
        print("%-4s image sent after %.0f s, next" % (node, time.time() - t0), flush=True)
        continue
    if not report(node, before, now, t0, result, buf):
        failed.append(node)
    elif a.mute:
        mute(node)
for node, before, t0, buf in pending:
    now = None
    # Its own deadline: with many Nodes in a round the first one's --timeout from its command has long run out by
    # here (2026-12-17: all eleven reported NOT updated while every one ran the new build).
    deadline = max(t0 + a.timeout, time.time() + 60)
    while time.time() < deadline:
        now = ping(node)
        if updated(before, now, time.time() - t0):
            break
        time.sleep(2)
    if not report(node, before, now, t0, None, buf):
        failed.append(node)
    elif a.mute:
        mute(node)
s.close()
print("not updated: " + ",".join(failed) if failed else "all updated; check again after 60 s of uptime (rollback)")
