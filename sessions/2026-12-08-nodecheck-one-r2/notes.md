# 2026-12-08 nodecheck-one R2 (in its case)

R2 (stripboard RC2, lochraster_v2, MAC 20:50:0d:07:89:38) in its case, on USB (COM3), gateway E0 (COM12) on
e7728e58. R2 on esptool USB flash of e7728e58 (2026-12-08, LIGHT by radio, OTA credentials in the image).

`python tools/bench/nodecheck_one.py --node R2=COM3 --gw E0=COM12 --out bench/sessions/2026-12-08-nodecheck-one-r2`:
23 / 23 PASS, 1 SKIP (SELFTEST external: no other node switched on). Stored params at boot: stored=5 applied=5
(trill-taper-rise). SELFTEST mic bit8 50.5, amp SNR 34.5 .. 44.6 dB.

Light, by radio after the check: `NET R2 LIGHT alt` -> LIGHT ok, 14 pixels, est 182 mA (seen by the owner earlier the
same day, every one of the twelve strips; on 12 V: 68 mA dark, 156 mA alt, 256 mA full white,
decisions/2026-12-08-nodes-on-12-v.md). The strip held in alt after the check.
