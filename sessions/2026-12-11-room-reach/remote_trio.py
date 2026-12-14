"""R3 leads, R6 and R8 answer, by remote control. The tempo swings slow -> fast -> slow over CYCLE s.
Stops when trio.stop exists."""
import serial, time, os, sys, math, random
S = os.path.dirname(os.path.abspath(__file__)); STOP = os.path.join(S, "trio.stop")
LEAD = "R3"; ANSWER = sys.argv[2].split(",") if len(sys.argv) > 2 else ["R6", "R8"]
CYCLE = float(sys.argv[1]) if len(sys.argv) > 1 else 120.0
if os.path.exists(STOP): os.remove(STOP)
s = serial.Serial(); s.port, s.baudrate, s.timeout = "COM14", 115200, 0.05; s.dtr = False; s.rts = False; s.open()
t0 = time.time()
def call(n, tempo):
    s.write(("NET %s RB CALL\n" % n).encode()); s.flush()
    print("%s %-3s call  tempo=%.2f" % (time.strftime("%H:%M:%S"), n, tempo), flush=True)
def wait(sec):
    end = time.time() + sec
    while time.time() < end and not os.path.exists(STOP):
        s.read(65536); time.sleep(0.05)
def lerp(a, b, t): return a + (b - a) * t
r = 0
while not os.path.exists(STOP):
    tempo = 0.5 - 0.5 * math.cos(2 * math.pi * (time.time() - t0) / CYCLE)   # 0 slow .. 1 fast
    gap = lambda: max(0.5, lerp(2.0, 0.45, tempo) * random.uniform(0.8, 1.25))
    call(LEAD, tempo)
    if random.random() < 0.25:                       # R3 insists: a second call
        wait(max(0.7, lerp(1.2, 0.7, tempo))); call(LEAD, tempo)
    order = ANSWER[:]; random.shuffle(order)
    for n in order:
        if random.random() < 0.85:
            wait(gap()); call(n, tempo)
    wait(lerp(10.0, 2.0, tempo) * random.uniform(0.75, 1.3)); r += 1
s.close(); print("stopped after", r, "rounds")
