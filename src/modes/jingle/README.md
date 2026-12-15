# Jingle: a piece of music across the room

Every node plays one voice of a piece; together they are the polyphony. The score goes to the nodes by radio as
text, and one broadcast starts them all on the same beat. Built as a side project: everything lives in this folder,
`tools/jingle/` and `test/test_jingle_*/`, plus one env block in `platformio.ini`, one word in
`src/net/RemoteCommandPolicy.h` and two decision files (`docs/decisions/2026-12-15-jingle-*`). Nothing here touches
detection, behavior, the Node's sound path or its params.

## How it works

- **A voice is text** (`Score.h`): `@brass e5:4 e5 e5:8 r:4 g5`, pitch and length in sixteenths (4 = a quarter, a
  note without `:n` lasts like the one before). `@name` picks the instrument; `k s h o c t` are drum hits (kick,
  snare, closed hat, open hat, crash, tom) with ticks like a note. One note is about 5 bytes, so a voice is one to
  six radio frames.
- **Load, check, start.** `jingle.py` sends `JINGLE LOAD <part> <notes>` to each node by name, asks every node for
  `JINGLE STATUS`, compares the node's `crc=` with its own, resends what did not arrive, and only then sends
  `NET * JINGLE GO in=3000 bpm=130`.
- **Sync without a clock.** GO carries a delay, not a time. Each node takes the first copy of the broadcast
  (`SeqFilter` drops the repeats) and starts `in` ms later, so the nodes differ by the radio's delivery jitter,
  a few ms, and then only by crystal drift (10 ppm: under 1 ms over a minute). Ticks are counted from the start in
  integer microseconds, so no rounding adds up over a song.
- **One note per node, plus drums.** `JingleSynth`, the mode's own writer on the I2S port (the Node's tone writer is
  not touched), plays one note at a time with drum hits mixed over it; the room is the chord. A change lands on the
  writer's 8 ms blocks, small next to a note, and a short gap closes every note so a repeated pitch is heard twice.
- **Instruments** (`Instruments.h`): `sine flute organ string brass reed bass pluck bell timp drums`, each a few
  overtones over the fundamental and an envelope (pluck, bell and timp die away). Overtones near the sample rate's
  limit are dropped, so a high note thins toward a sine. Drum hits are clips computed at boot (about 45 kB).
- **Range.** C2 to E7 (65 Hz to 2.6 kHz). The small speaker carries a sine only from about 140 Hz, clearly from
  180 Hz (measured below); an instrument with overtones is heard lower, because the ear takes the fundamental from
  them. The host tools fold each voice to its instrument's floor (sine and flute C#3, bell C4, the rest C2).

## Build and flash

`esp32dev-jingle` (D-AMP), `esp32dev-lr1-jingle`, `esp32dev-lr2-jingle`: the same board rules as every other mode
(CLAUDE.md, "Boards"; never a D-AMP image on a stripboard node). The jingle image does not listen and does not touch
the stored params, so a board comes back from it with its Node saves. Update the nodes with the usual OTA
(`tools/bench/otaserve.py`, `NET <name> OTA ...`), a few at a time.

The gateway (`esp32dev-gateway`) stays on USB; `jingle.py` talks to it.

## Playing

```
python tools/jingle/jingle.py list
python tools/jingle/jingle.py show jingle                     # the voices as the nodes will get them
python tools/jingle/jingle.py play jingle --nodes R1,R2,R3,R4,R5,R6,R7,R8,R9,R10,R11,R12 --dry-run
python tools/jingle/jingle.py play jingle --nodes R1,...,R12 --port COM8 --bpm 130 --repeat 2
python tools/jingle/jingle.py play --midi theme.mid --bars 0-20 --max-voices 12 --nodes R2,R1,...,R12 --port COM8
python tools/jingle/jingle.py light --port COM8 --hold 55 --decay 1200 [--save]
python tools/jingle/jingle.py status --nodes R1,...,R12 --port COM8
python tools/jingle/jingle.py stop --port COM8
```

Voice 1 goes to the first node of `--nodes`, and so on. The pieces put the tune first and the bells last, so with
fewer nodes the last voices drop. Put the nodes in the order you want the sound to go round the room: in Jingle
Bells the tune hops from node to node a bar at a time (voices 1 to 4).

`--midi` reads a Standard MIDI file: one voice per track and channel, a chord or an overlap becomes extra voices
(a node plays one note), notes quantized to sixteenths (a triplet feel is lost). Each voice takes the instrument of
its General MIDI program and is folded to that instrument's floor; channel 10 becomes one drum voice. `--bars 0-20`
cuts a window (4/4 assumed; the tempo is the one at the window's start), `--max-voices N` keeps every track's top
line before any track's second. The voices come highest first and the drums last, so with `--nodes` listed front
to back (the room's layout) the tune is at the front and the bass and drums at the back.

Loading goes to every node at a quarter second per part; a node that missed a part gets its voice again alone, at
0.8, then 1.5, then 2.5 s per part, and the tool prints which part it lost (the back-row node R12 lost parts at the
fast pace on 2026-12-15).

Node commands, by USB or radio: `JINGLE LOAD <part> <notes>`, `JINGLE SAVE`, `JINGLE FORGET`,
`JINGLE GO [in=ms] [bpm=n]`, `JINGLE STOP`, `JINGLE STATUS`, `JINGLE TONE <30..7900 Hz> [ms]` (a plain sine test
tone), `JINGLE LIGHT ...` (below), `JINGLE VOL [0..100] [save]` (the output level in % of the build's tone
amplitude; it takes effect while playing, `save` keeps it in the `jingle` namespace, key `vol`). A lost part is detected (parts must arrive in order) and the status `crc=` (which
covers the instrument) and `inst=` show what a node really holds.

## Saved on the node

`play` ends by sending `JINGLE SAVE` (turn it off with `--no-save`), and each node then keeps its voice in its own NVS
namespace `jingle`, the instrument under its own key (the Node's `params` and its saved values are not touched). After a reboot or a power cycle the
node boots with the voice loaded (`JINGLE boot ... stored_notes=N`; `JINGLE STATUS` shows `saved=1`), so the room
can replay without loading: `python tools/jingle/jingle.py go --port COM8 --bpm 130`. The tempo is not stored; GO
carries it. A new `JINGLE LOAD 0 ...` replaces the stored voice in memory, and `JINGLE SAVE` replaces the stored copy;
`JINGLE FORGET` erases it. SAVE refuses while a voice plays (a flash write can stall the loop).

## The light

The strip on the board's light pin (when the build has one; `light=1` in the boot line) pulses with the notes. The
colour follows the register, so the room's grouping shows: red for the bass (C3 and below), through green, to blue
at C6, then paler to white by C7; a drum hit is a short flash in its drum's colour (kick magenta, snare yellow,
hat cyan, open hat teal, crash white, tom orange), as long as the drum sounds. A note flashes at full brightness and falls to
the hold level over the fall time (defaults 55 % and 1.2 s), so a long note stays lit and a short one is a pulse; a
rest or the gap between notes is almost dark, and an idle node glows warm as in the echo modes. The nodes flash
together because they sound together.

`JINGLE LIGHT hold=0..100 decay=20..5000 rest=0..100 idle=0..100 [save]` sets the levels (percent, ms) without an
update, by radio to one node or `*`; `save` keeps them over a reboot (NVS `jingle`, key `light`, not the Node's
params: docs/decisions/2026-12-15-jingle-light-settings.md). Colours and the register span are constants in
`JingleLight.h` (host-tested in `test/test_jingle_light`).

## Done from the first room run's plan (2026-12-15)

- **Long notes in the light:** a note falls to the hold level over 1.2 s (was 35 % in 250 ms); settable.
- **Colour by register:** red C3 and below, green in the middle, blue at C6, white by C7; drum hits white.
- **Light settings by command:** `JINGLE LIGHT`, stored in the jingle namespace
  (docs/decisions/2026-12-15-jingle-light-settings.md).
- **Bass:** measured on R12 by ear, one tone at a time, 3 s each: 120 Hz super faint, 130 a bit there, 140 there,
  160 there but still faint, 180 acceptable, 200 a big jump. A sine voice is folded to C#3 (139 Hz) at the lowest;
  instruments with overtones go down to C2 (docs/decisions/2026-12-15-jingle-instruments-and-drums.md).
- **Percussion and instruments:** drum hits and `@instrument` voices, the MIDI reader maps both.
- **Load pace:** per node, slower after a miss, the lost part logged.

## Still open

- How the instruments and drums sound in the room, and whether the overtone bass carries at the back (not heard yet).
- The light's levels in the room (`JINGLE LIGHT` lets them be tuned there).
- The bass floor on a second node: one speaker by one listener so far.
- Whether R12's losses are distance or collisions: the tool now logs the lost part.

## Adding a piece

Write a function in `tools/jingle/songs.py` that returns twelve voices of equal length (`[(midi, ticks)]` each)
and the tempo, and put it in `SONGS`. `python tools/jingle/test_jingle.py` checks the lengths, the note limit
(320 per voice) and the range.

## The pieces

- `jingle`: Jingle Bells (public domain), the chorus twice, 16 bars of 4/4 in C: four nodes pass the tune round a
  bar each, one plays it an octave up throughout, one a diatonic third below, two the chord's third and fifth, two
  an oom-pah bass, two sleigh bells on the off-beats. 30 s at 130 bpm.
- `startrek`: **not the theme.** I did not trust my memory of the real melody, and it is not public domain, so this
  is a placeholder in the spirit of it: twelve nodes join a beat apart on a rising chord, then a fanfare over
  D, G, A, D with a shimmer. Replace it with a MIDI file of the real theme (`--midi`) or write its notes into
  `songs.py`.

## Checks, and what they do not show

Host: `pio test -e native-test-behavior` (`test_jingle_score`: pitches, the text, the clock, the millisecond wrap, the
stored bytes; `test_jingle_light`)
and `python tools/jingle/test_jingle.py`. CI compiles the three envs. **Nothing here has run on a board:** the
sync, NVS saving, the light, the 8 ms block timing and how twelve small speakers sound together are open until the first bench run.
Suggested first run: one node (`JINGLE TONE 440`, then a single voice by USB), then two with a scope or a phone
recording to see the offset of the starts, then the room.
