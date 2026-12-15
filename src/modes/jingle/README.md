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
python tools/jingle/jingle.py play --midi theme.mid --nodes R1,...,R12 --port COM8
python tools/jingle/jingle.py stop --port COM8
```

Voice 1 goes to the first node of `--nodes`, and so on. The pieces put the tune first and the bells last, so with
fewer nodes the last voices drop. Put the nodes in the order you want the sound to go round the room: in Jingle
Bells the tune hops from node to node a bar at a time (voices 1 to 4).

`--midi` reads a Standard MIDI file: one voice per track and channel, a chord or an overlap becomes extra voices
(a node plays one tone), the voices are ordered highest first so the melody is kept and the bass dropped first,
tempo from the file, notes quantized to sixteenths (a triplet feel is lost). Percussion is skipped.

Node commands, by USB or radio: `JINGLE LOAD <part> <notes>`, `JINGLE SAVE`, `JINGLE FORGET`,
`JINGLE GO [in=ms] [bpm=n]`, `JINGLE STOP`, `JINGLE STATUS`, `JINGLE TONE <30..7900 Hz> [ms]` (a plain sine test
tone), `JINGLE LIGHT ...` (below). A lost part is detected (parts must arrive in order) and the status `crc=` (which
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
at C6, then paler to white by C7; a drum hit is a short white flash. A note flashes at full brightness and falls to
the hold level over the fall time (defaults 55 % and 1.2 s), so a long note stays lit and a short one is a pulse; a
rest or the gap between notes is almost dark, and an idle node glows warm as in the echo modes. The nodes flash
together because they sound together.

`JINGLE LIGHT hold=0..100 decay=20..5000 rest=0..100 idle=0..100 [save]` sets the levels (percent, ms) without an
update, by radio to one node or `*`; `save` keeps them over a reboot (NVS `jingle`, key `light`, not the Node's
params: docs/decisions/2026-12-15-jingle-light-settings.md). Colours and the register span are constants in
`JingleLight.h` (host-tested in `test/test_jingle_light`).

## Planned

- **Long notes in the light** (owner, 2026-12-15, first room run): a held note settles to `kHoldBright` (35 %) within
  `kDecayMs` (250 ms), so a long note looks like any short one after its flash. Make long holds readable. Options
  offered, not chosen yet: a held note stays near full brightness, or fades slowly (1-2 s), or swells while it lasts.
  The levels are constants in `JingleLight.h`; making them `JINGLE` settings would let the room tune them without an
  update.
- **Colour by register** (owner's choice, 2026-12-15): the hue follows how high a note is, not its pitch class: low
  voices warm (red, orange), the middle green, high blue to white. Today `hueOfMidi` maps the pitch class round the
  wheel (C red), so the bass at the back and the strings at the front can share a colour and the room's grouping by
  register (layout.txt order) does not show. The mapping over the speaker's range (G#2 to E7) and the white end are
  open.
- **Lower bass** (owner asked for 60 or 30 Hz, 2026-12-15): measure first. `kMinMidi` 44 (G#2, 104 Hz) and `JINGLE
  TONE`'s 100 Hz floor are a guess at what the small speaker renders, not a measurement. Listen to test tones from 60
  to 120 Hz on one node in the room; if 70-80 Hz still carries, lower `kMinMidi` (and `score.py`'s copy, and TONE's
  floor) so the bass is not folded up an octave. 30 Hz is out of reach of this speaker. Below its floor a sine is
  heard only through its harmonics, and a sine has none: a richer wave would let the ear fill in the fundamental,
  but that leaves "cheap sines".
  **Measured on R12, 2026-12-15** (`JINGLE TONE` 30-300 Hz, 2 s each, the owner by ear in the room): nothing from 120
  Hz down; on the way up "faint", "there", "good" over 140, 160 and 200 Hz (the order of the replies, the exact step of
  each is not certain). So the floor goes *up*, not down: about 150-160 Hz (D#3-E3, MIDI 51-52) instead of G#2, and the
  bass folds up one octave more. Repeat on a second node before changing `kMinMidi`.
  One tone at a time, 3 s each, same node and listener: 120 Hz super faint, 130 a bit there, 140 there, 160 there but
  still faint, 180 acceptable, 200 a big jump. Audible from about 140 Hz (C#3, MIDI 49), carrying from about 180 Hz
  (F#3, MIDI 54). A floor of F#3 keeps every bass note clearly heard; C#3 keeps more range at a quieter bottom.
- **Percussion:** the MIDI reader skips channel 10. In the Star Wars run (2026-12-15) the drum hits became a tick line
  by hand (one sixteenth per hit: cymbal E7, snare D7, the rest A6, highest wins on a shared beat), and the timpani took
  a voice. Worth folding into `midi.py` as an option.
- **Load pace:** at `PACE_S` 0.25 s the back-row node R12 (farthest from the gateway) lost a part on every try three
  times in a row, and `play` gave up. The same lines sent 0.8-1.5 s apart all arrived. A slower pace per resend, or
  per node after a miss, would fix it (bench/sessions/2026-12-11-room-reach/notes.md, 2026-12-15).

Checked against the code (2026-12-15), what the items above need beyond their text:

- **Order:** load pace first (Python only, and every room run needs it), then colour by register, then long notes,
  then the light settings by command (their knobs are clear only once the first two are settled).
- **Load pace:** a node that misses a part refuses everything until part 0 comes again, and `cmd_play` resends at the
  same pace, so each retry fails alike. Slow down per node after a miss (0.25, 0.8, 1.5 s); STATUS's `next_part` says
  how far it got. Whether the loss is distance or collisions with replies is not shown: log the lost part. Put the
  pacing in pure functions tested in `test_jingle.py`.
- **Colour by register:** spread evenly over MIDI 44-100, the real voices (about 55-84) all come out green: it needs an
  anchor range or a curve. `lightFrame` sets `sat = 1` today and must take saturation from the mapping. White is
  reachable (sat 0) and stays under the current cap, but at full brightness it draws up to three times a primary and
  looks much brighter; saturated blue looks dimmest. The idle and rest hue (35, warm) matches a low note's orange.
  Rewrites the two hue tests in `test_jingle_light`.
- **Long notes:** "stay bright" and "slow fade" change only `lightFrame`; a swell needs the note's length, which
  `Player` does not expose yet. `test_a_note_flashes_then_settles` expects the hold level at 2 s and changes with a
  slow fade. Gaps closing a note are 10-40 ms against 20 ms light frames, so fast repeats can blur.
- **Light settings by command:** store them under their own key in the `jingle` NVS namespace, not as registered
  params: the echo modes' params live in the Node's `params` namespace, which PARAM RESET clears, against this
  mode's promise to leave the Node's saves alone. A `JINGLE LIGHT ...` command departs from "every tunable knob is a
  registered param" (CLAUDE.md), so it needs a `docs/decisions/` file first.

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
