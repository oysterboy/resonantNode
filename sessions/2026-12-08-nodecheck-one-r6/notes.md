# 2026-12-08 nodecheck-one R6 (in its case)

R6 (stripboard RC2, lochraster_v2, MAC b8:d6:1a:2b:7e:d8) in its case, on USB (COM3), gateway E0 (COM12) on
e7728e58. R6 came on 78c50c2b (2026-12-07, no OTA credentials), USB-flashed with esp32dev-lr2 built at e241894d
(the firmware code of e7728e58).

`python tools/bench/nodecheck_one.py --node R6=COM3 --gw E0=COM12 --out bench/sessions/2026-12-08-nodecheck-one-r6`:
23 / 23 PASS, 1 SKIP (SELFTEST external: no other node on). stored=5 applied=5 (trill-taper-rise kept). SELFTEST mic
bit8 49.8. Amp: over USB median 44.8 dB, one chirp at 28.1 (the rest up to 46.7); by radio 45.2 .. 48.7 dB. The
check passes on the median; the single low chirp is one noisy moment (the space heater's fan on), not the board,
since the repeat a minute later had none. Boot baseline active after 5.7 s.

Light by radio after the check, every step answered ok: off; red, green, blue at 60 %; alt; LIGHT 100; auto;
RB CALL (queued, played).
