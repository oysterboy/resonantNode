# 2026-12-08 nodecheck-one R5 (in its case)

R5 (stripboard RC2, lochraster_v2, MAC 10:52:1c:9c:3d:fc) in its case, on USB (COM3), gateway E0 (COM12) on
e7728e58. R5 came on 78c50c2b (2026-12-07, no OTA credentials), USB-flashed with esp32dev-lr2 built at e241894d
(the firmware code of e7728e58).

`python tools/bench/nodecheck_one.py --node R5=COM3 --gw E0=COM12 --out bench/sessions/2026-12-08-nodecheck-one-r5`:
23 / 23 PASS, 1 SKIP (SELFTEST external: no other node on). stored=5 applied=5 (trill-taper-rise kept). SELFTEST mic
bit8 49.9. Amp over USB median 41.8 dB, one chirp at 31.3 (the rest up to 47.9); by radio 41.8 .. 46.9 dB. The low
chirp is one noisy moment, not the board: the repeat by radio had none (as R6's 28.1 the same day; R5 was among the
weakest in the 2026-12-07 audio checks, docs/lab/2026-12-07-rc2-batch-boards.md). Boot baseline active after 6.3 s.

Light by radio after the check, every step answered ok: off; red, green, blue at 60 %; alt; LIGHT 100; auto;
RB CALL (queued, played).
