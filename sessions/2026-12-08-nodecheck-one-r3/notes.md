# 2026-12-08 nodecheck-one R3 (in its case)

R3 (stripboard RC2, lochraster_v2, MAC b8:d6:1a:2b:33:f0) in its case, on USB (COM3), gateway E0 (COM12) on
e7728e58. R3 came on 78c50c2b (2026-12-07, no OTA credentials), USB-flashed with esp32dev-lr2 built at e241894d
(the same firmware code as e7728e58, docs commits only between).

`python tools/bench/nodecheck_one.py --node R3=COM3 --gw E0=COM12 --out bench/sessions/2026-12-08-nodecheck-one-r3`:
23 / 23 PASS, 1 SKIP (SELFTEST external: no other node on). stored=5 applied=5 (trill-taper-rise kept across the
flash). SELFTEST mic bit8 50.1, amp SNR 39.0 .. 45.8 dB. The space heater's fan was on in the room (as in R2's second
SELFTEST); boot baseline active after 17.4 s (R2: 4.2 s), the quiet gate waiting.

Light by radio after the check, every step answered ok: off; red, green, blue at 60 %; alt (14 pixels, est 182 mA);
LIGHT 100 (est 367 mA); auto; RB CALL (queued, played).
