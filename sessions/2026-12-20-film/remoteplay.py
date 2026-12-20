"""Remote-controlled play for a close-up: R3 leads, R4 and R8 answer, all deaf and passive, every call sent by radio.
The 2026-12-14 trio (room-reach/remote_trio.py) on today's firmware and tools:

  python remoteplay.py [--lead R3] [--answer R4,R8] [--setup one] [--seconds 240] [--cycle 120] [--gateway COM14]

Setup: the nodes muted, the setup's preset (default one: b-rc5, every node on one pitch; owner 2026-12-20: R8 joins,
one pitch), then passive:
no idle call, no chain (call_enabled 0, chain_length 0) and deaf (every onset point and the shared onset at the
registry's top, 200000, so they answer nothing of their own); every value read back. Play: the lead calls, a second
call one round in four, each answerer 85 % of rounds after a gap; the tempo swings slow -> fast -> slow over --cycle
(answers 2.0 -> 0.45 s after, pauses 10 -> 2 s). Ends after --seconds or when remoteplay.stop exists: both muted,
PARAM LOAD (their stored values back, the onset tables included), muted again. Nothing stored.
"""
import argparse
import math
import os
import random
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "bench"))
import netparams  # noqa: E402
import roomsetup  # noqa: E402

DEAF = {"detection.scalar_onset_%d" % hz: 200000 for hz in range(2000, 3750, 250)}
DEAF.update({"detection.scalar_onset_threshold": 200000, "detection.scalar_release_threshold": 150000,
             "behavior.call_enabled": 0, "behavior.chain_length": 0})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lead", default="R3")
    ap.add_argument("--answer", default="R4,R8")
    ap.add_argument("--setup", default="one", help="roomsetup setup: one = every node on one pitch (b-rc5)")
    ap.add_argument("--seconds", type=float, default=240)
    ap.add_argument("--cycle", type=float, default=120)
    ap.add_argument("--gateway", default="COM14")
    a = ap.parse_args()
    answer = a.answer.split(",")
    nodes = [a.lead] + answer
    stop = os.path.join(HERE, "remoteplay.stop")
    if os.path.exists(stop):
        os.remove(stop)
    log = open(os.path.join(HERE, "remoteplay_%s.log" % time.strftime("%Y-%m-%d-%H%M%S")), "a", encoding="utf-8")
    link = netparams.Link(netparams.open_port(a.gateway), radio=True, log=log)

    def say(t):
        line = "%s %s" % (time.strftime("%H:%M:%S"), t)
        print(line, flush=True)
        log.write(line + "\n")
        log.flush()

    say("SETUP  %s (%s) on %s, muted" % (a.setup, roomsetup.SETUPS[a.setup][0], " ".join(nodes)))
    bad = roomsetup.run(link, a.setup, nodes, muted=True, say=lambda t: say("       " + t))
    for n in nodes:
        wrong = link.apply(n, DEAF, 3)
        say("       %s passive and deaf %s" % (n, "ok" if not wrong else "NOT confirmed %s" % sorted(wrong)))
        if wrong:
            bad.append(n)
    if bad:
        say("not ready: %s; muted, stopping" % " ".join(bad))
        finish(link, nodes, say)
        return
    for n in nodes:
        link.apply(n, {"output.silent": 0}, 3)
    say("ACTION remote play, %s leads, %s answer%s, %d s" % (a.lead, " ".join(answer), "s" if len(answer) > 1 else "",
                                                           a.seconds))
    t0 = time.time()
    end = t0 + a.seconds

    def wait(sec):
        until = min(time.time() + sec, end)
        while time.time() < until and not os.path.exists(stop):
            link.ser.read(65536)
            time.sleep(0.05)

    def live():
        return time.time() < end and not os.path.exists(stop)

    def call(n, tempo):
        link.ser.write(("NET %s RB CALL\n" % n).encode())
        say("       %-3s call  tempo=%.2f" % (n, tempo))

    rounds = 0
    while live():
        tempo = 0.5 - 0.5 * math.cos(2 * math.pi * (time.time() - t0) / a.cycle)  # 0 slow .. 1 fast
        call(a.lead, tempo)
        if random.random() < 0.25:  # the lead insists: a second call
            wait(max(0.7, 1.2 + (0.7 - 1.2) * tempo))
            if live():
                call(a.lead, tempo)
        order = answer[:]
        random.shuffle(order)
        for n in order:
            if random.random() < 0.85 and live():
                wait(max(0.5, (2.0 + (0.45 - 2.0) * tempo) * random.uniform(0.8, 1.25)))
                if live():
                    call(n, tempo)
        wait((10.0 + (2.0 - 10.0) * tempo) * random.uniform(0.75, 1.3))
        rounds += 1
    say("CUT    after %d rounds" % rounds)
    finish(link, nodes, say)


def finish(link, nodes, say):
    for n in nodes:
        link.apply(n, {"output.silent": 1}, 3)
        loaded = link.load(n)
        wrong = link.apply(n, {"output.silent": 1}, 3)
        say("       %s %s, %s" % (n, "stored values back" if loaded else "PARAM LOAD NOT confirmed",
                                  "muted" if not wrong else "MUTE NOT CONFIRMED"))
    say("done")


if __name__ == "__main__":
    main()
