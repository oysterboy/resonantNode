# A call that travels: what the simulation says

Status: open research, 2026-12-24. Simulation only; nothing here ran on a board or in a room.
Purpose: can the field pass a call from neighbour to neighbour with the params it has (BEH-014), and what does it need
from the room.
Tools: native-fieldsim (the firmware's own `ResonantBehavior`), driven by `tools/sim/travel.py`.

## Answer

**Yes, with params alone.** Starting from tryout-b-rc5, four values make every node pass a call on once and then rest:

```text
behavior.chain_length 2       the heard call and the own one fill the level: one answer, then the rest
behavior.start_chance_pct 100 every call heard is passed on
behavior.answer_spread_ms 0   no random wait, so the order is the distance
behavior.rest_ms 16000        as in b-rc5; 4 to 30 s made no difference on a clean line
```

The call then runs from one end to the other, each node once, never more than two sounding. How far it gets depends on the
hearing.

## Does the simulation match the tryout?

`travel.py check`: b-rc5 on the tryout's layout, 10 drawn rooms, against the three logged runs.

| | Logged | Simulated (neighbours 85 %, two steps 26 %, further 2 %) |
|---|---|---|
| Calls per chain, median | 74-77 | 63 |
| Nodes per chain | 12 | 12 |
| Chain length | 15-17 s | 16 s |
| Field quiet | 53-56 % | 54 % |
| Calls per minute | 124 | 100 |
| Answers within 2 s | 8.2-8.3 | 7.0 |
| Calls overlapping another | 79-80 % | 91 % |

Close in shape, about a fifth too few calls and too much overlap. Good enough to compare settings, not to predict counts.

## A line of 16, started at one end

"Hears" is the share of pairs that hear each other one / two / three and more steps apart. Of the calls such a pair
hears, 2 % are missed at random (an assumption). "Crowded": more than two calls sounding at once.

| Setting | Hears | Reaches the end | In order, node by node | Crowded |
|---|---|---|---|---|
| b-rc5 as it is | 100/10/0 | 1 % | 96 % | 2 % |
| passed on once | 100/0/0 | 74 % | 100 % | 0 % |
| passed on once | 100/10/0 | 81 % | 100 % | 0 % |
| passed on once | 100/25/0 | 84 % | 100 % | 0 % |
| passed on once | 100/25/2 | 91 % | 89 % | 46 % |
| passed on once | 90/10/0 | 15 % | 100 % | 0 % |

- **A lost call ends the journey.** On a line each node is the only way on. With 0 / 2 / 5 / 10 % of the calls missed,
  100 / 81 / 55 / 29 % reach the end (100/10/0). Neighbour pairs that never hear each other are worse: at 90 % of the
  pairs hardly any call gets through.
- **Far hearing breaks the order, near hearing twice over does not.** Hearing two steps is harmless and helps a little.
  2 % of the pairs three or more steps apart is enough for several fronts at once.
- So for this piece the calibration should aim at: **every neighbour, two steps allowed, nothing further.** That is not
  the strict rule the owner leaned to (few far nodes, some neighbours missed); on a line missed neighbours cost most.
- **The speed is the wait.** `behavior.wait_after_heard_ms` 0 / 150 / 500 / 1000 takes the call to the end in about 5 / 7 /
  12 / 18 s (median, broken journeys included).
- **Passing on twice** (chain length 3) changed nothing: a repeat finds the next node no better.
- **Who starts.** If any node may call after 30 s of silence, calls meet and cross (24 % crowded); at 120 s, 13 %. A call
  that starts in the middle runs both ways.

## Call again if nobody passes it on

In the firmware since 2026-12-24, off by default and not yet run on a board (`behavior.call_again`,
`behavior.call_again_after_ms`; decisions/2026-12-24-call-again-when-nobody-passes-it-on.md). The simulation runs the
firmware's own code. A node that hears no call within a set time after its own
ended calls once more. The line of 16, started at one end, every neighbour able to hear, nobody further:

| Calls missed | Reaches the end, no repeat | One repeat | Two repeats |
|---|---|---|---|
| 2 % | 74 % | 99 % | 99 % |
| 5 % | 45 % | 94 % | 95 % |
| 10 % | 18 % | 79 % | 89 % |
| 20 % | 4 % | 43 % | 63 % |
| 5 %, in deaf spells of about 0.5 s | 48 % | 95 % | 96 % |
| 5 %, in deaf spells of about 3 s | 45 % | 70 % | 84 % |

- **One repeat is enough up to about 5 % missed.** The call stays in order and is not crowded; a node calls 1.1-1.2 times
  on average. The last node always calls twice, since nobody follows it.
- **It does not help a pair that never hears each other:** 9 % against 14 % with one neighbour pair in ten deaf. That stays
  the calibration's and the placing's job.
- **It fails by false repeats.** A node that misses the answer to its call repeats although the call went on. The node at
  the front can take that repeat for its own call being passed on, and gives up.
- **So the delay matters.** At 5 % missed (552 calls each), a repeat 700-800 or 1200-2000 ms after the own call's end brings
  92-95 % to the end, 900-1100 ms only 85-86 %: there the false repeats land on the next calls and set off more of them. The
  bad window moves with the call's length and the wait. The table uses 1200 ms.
- In the hall it adds nothing but calls: every node is reached without it.

The two rows with deaf spells, the pair that never hears, the hall and most of the delays are from the simulator's
prototype of the rule, which gave the same results within 1-5 points.

## The hall, 4 x 4

The same setting gives a ripple, not a journey: every node reached, in 1.6 s, with most calls crowded. Missed calls
hardly matter, since each node has several ways to hear. A longer wait would slow the ripple.

## What the simulation leaves out

How the calls are lost: here at random and independently, in a room by place, pitch and noise. Loudness (a near call
masking a far one). Two overlapping calls are always lost as one too long; the board may do better, as the overlap row
above suggests. The corridor's own hearing, which only the probe can tell.

## Next

1. Put the probe's hearing into `travel.py` in place of the assumed shares.
2. The line on the desk: a few nodes, near-field level, the four params. Is the order audible?
3. The same line with `behavior.call_again` 1 and 0: does the repeat help, and does it sound like one call or two?
