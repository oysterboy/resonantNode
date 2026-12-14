"""R9 and R10 by remote control: a call, an answer after GAP s, a pause; every third round R10 starts. Stops when the stop file exists."""
import serial, time, os, sys
S = os.path.dirname(os.path.abspath(__file__)); STOP = os.path.join(S, "duet.stop")
GAP, PAUSE = float(sys.argv[1]) if len(sys.argv) > 1 else 1.0, float(sys.argv[2]) if len(sys.argv) > 2 else 8.0
if os.path.exists(STOP): os.remove(STOP)
s = serial.Serial(); s.port, s.baudrate, s.timeout = "COM14", 115200, 0.05; s.dtr = False; s.rts = False; s.open()
def call(n):
    s.write(("NET %s RB CALL\n" % n).encode()); s.flush(); print(time.strftime("%H:%M:%S"), n, "call", flush=True)
r = 0
while not os.path.exists(STOP):
    a, b = ("R10", "R9") if r % 3 == 2 else ("R9", "R10")
    call(a); time.sleep(GAP); call(b)
    t = time.time()
    while time.time() - t < PAUSE and not os.path.exists(STOP):
        s.read(65536); time.sleep(0.2)
    r += 1
s.close(); print("stopped after", r, "rounds")
