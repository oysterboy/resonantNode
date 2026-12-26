# Roadmap - Hardware (HW)

Status: active roadmap (opened 2026-10-30, owner: "let's not forget finishing the resonant room, building a proto
and then 10 PCBs and cases"; "a handmade Streifenraster job").
Scope: the installation's nodes as built objects: a prototype on stripboard, then ten boards and ten cases. The
firmware side of ten nodes (the roster, the field measured at five) is noted here and runs through the Behavior
and Node roadmaps.
The first twelve boards are done (HW-001 to HW-004, `roadmap archive/roadmap-changelog.md`); what is open is below and
sequenced in `roadmap-0-steps.md`.

---

## Status legend

```text
[LANDED]    Verified in current code / built.
[PARTIAL]   Present, but not yet in the intended final shape.
[TODO]      Next step.
[DEFERRED]  Intentionally later.
[REMOVED]   No longer part of the active plan.
```

## What exists

Twelve stripboard nodes in cases (R1-R12, `src/app/NodeRoster.h`, pinout lochraster_v2), on 12 V, in the field from
2026-12-07 to 12-21. Five hand-wired breadboard nodes (E1-E5) and the gateway E0. Handmade by the owner.

---

### HW-006 - the nodes travel: power at a distance, spares

Status: TODO (owner 2026-12-24)

What: current and voltage at the far end of the strand at full white, and the 5 V rail with the light at its cap in the
closed case, neither measured so far; the supply for the chosen room (up to 40 m); spares; which boards carry R1's
flash type; speaker or mic behind the 3500-4500 Hz hump. A batch of four more boards is open until the room probe,
after 2027-02-09.
