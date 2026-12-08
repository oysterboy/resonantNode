# 2026-12-08 nodecheck-one R4 (in its case)

R4 (stripboard RC2, lochraster_v2, MAC b8:d6:1a:14:53:14) in its case, on USB (COM3), gateway E0 (COM12) on
e7728e58. R4 came on 78c50c2b (2026-12-07, no OTA credentials), USB-flashed with esp32dev-lr2 built at e241894d
(the firmware code of e7728e58).

`python tools/bench/nodecheck_one.py --node R4=COM3 --gw E0=COM12 --out bench/sessions/2026-12-08-nodecheck-one-r4`:
23 / 23 PASS, 1 SKIP (SELFTEST external: no other node on). stored=5 applied=5 (trill-taper-rise kept). SELFTEST mic
bit8 50.3, amp SNR 43.0 .. 44.7 dB. Boot baseline active after 15.8 s (the quiet gate; the space heater's fan on,
as for R3).

Light by radio after the check, every step answered ok: off; red, green, blue at 60 %; alt; LIGHT 100; auto;
RB CALL (queued, played).
