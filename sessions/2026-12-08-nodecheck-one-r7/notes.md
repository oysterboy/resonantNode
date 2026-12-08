# 2026-12-08 nodecheck-one R7 (in its case)

R7 (stripboard RC2, lochraster_v2, MAC 24:dc:c3:4b:7d:74) in its case, on USB (COM3), gateway E0 (COM12) on
e7728e58. R7 came on 78c50c2b (2026-12-07, no OTA credentials), USB-flashed with esp32dev-lr2 built at e241894d
(the firmware code of e7728e58).

`python tools/bench/nodecheck_one.py --node R7=COM3 --gw E0=COM12 --out bench/sessions/2026-12-08-nodecheck-one-r7`:
22 / 23 PASS, 1 SKIP. The failed check is the first SELFTEST (over USB): amp FAIL reason=unstable, the tone
alternating 1.03 M / 0.28 M from chirp to chirp, tone_spread 3.76 (max 1.30), SNR 35.7 .. 54.3 dB. **The board ran on
USB power only for that run** (owner): the amp starved on the USB 5 V. With the 12 V supply on, every later run was
steady: SELFTEST by radio in the same check PASS (tone ~0.80 M, spread 1.01, 43.0 .. 53.0 dB), and two more SELFTESTs
over USB PASS (spread 1.00, 47.5 .. 53.6 dB). The board is fine; a SELFTEST amp result on USB power alone is not a
board result.

stored=5 applied=5 (trill-taper-rise kept). Mic bit8 in range. Boot baseline active after 6.3 s. R7's tone (~0.80 M)
is about twice the other RC2 boards' (R2 ~0.44 M): louder in the room, or a closer mic in the case.

Light by radio after the checks, every step answered ok and seen by the owner: off; red, green, blue at 60 %; alt;
LIGHT 100; auto; RB CALL (queued, played).
