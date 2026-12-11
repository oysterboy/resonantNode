import serial, sys, time
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
b, silent, call = sys.argv[2], sys.argv[3], sys.argv[4]
for path, v in (("output.silent", silent), ("behavior.call_enabled", call)):
    for _ in range(3):
        s.reset_input_buffer(); s.write(("NET %s PARAM SET %s %s\n" % (b, path, v)).encode()); time.sleep(1.4)
        if "status=ok" in s.read(65536).decode(errors="replace"): print(b, path, v, "ok"); break
    else: print(b, path, v, "FAILED")
s.close()
