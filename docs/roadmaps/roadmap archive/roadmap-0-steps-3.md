# Roadmap Steps, phase 3: the finished steps

Status: archive of the phase opened 2026-12-24 (steps 32 on): the finished steps in step order.
Scope: each step's full text as it stood when it closed: its plan, progress lines and gate results.
Purpose: the active `docs/roadmaps/roadmap-0-steps.md` keeps a header, a Result line and a pointer here per
finished step.

---

32. [DONE 2026-12-26] Close the tryout (PC, docs).
   Issue #104 (its open boxes), #102 for the tag.
   - The old steps are closed or moved (2026-12-24, the phase archive). Statuses brought up to date (A1-A7, O4).
   - One place that names the current presets and the stored state (P2, P3).
   - The final state tagged (issue #104): node firmware, bench data, Jingle.
   - A lighter rule for bench sessions (O3): notes with a firmware line, one topic per session, no backfill.
   - 2026-12-26, prepared: the status table (a light row, the lr2 board), OUT-008 to the archive, the decisions index, the
     spec's light section (7.4), the switch rule's line under BEH-009, firefly-sync.md with the room's results. The current
     presets and the stored state in notes_manual.md, "In play" and "Where a value comes from"; the stored state as a
     preset, `tryout-stored-2026-12-19` (equal to what all twelve listed at PARAM LOAD on 2026-12-19; not sent to a board);
     `pretryout_glide` complete again (equal to the firmware's defaults, compared on the host). The session rule:
     decisions/2026-12-26-room-sessions-need-notes-not-json.md. The lab notes: the second as-left check added.
   - Open, the owner's: read and accept both lab notes (docs/lab/2026-12-21-tryout.md, its last section holds the
     questions; docs/lab/2026-12-21-radio-firmware-power.md, "Open"); the three tags, prepared, not pushed:

     ```text
     git tag -a tryout-as-left f62a763b -m "The Node image R1 to R12 ended the tryout on (bench sessions/2026-12-19-as-left)"
     git tag -a tryout-bench-data b64a23ff -m "Bench data at the end of the tryout, distances corrected"
     git tag -a tryout-jingle 859a3a06 -m "Jingle node image of 2026-12-15 (its gateway ran a7a18e54)"
     git push origin tryout-as-left tryout-bench-data tryout-jingle
     ```

   - Gate: no step in the steps file has a date in the past (2026-12-26: none has); the lab notes accepted by the owner.
     2026-12-26: both lab notes accepted by the owner. Gate met.
   - Left open, not part of the gate: the three tags. The owner reported them pushed on 2026-12-26; GitHub listed none of
     them the same day (`git ls-remote`, the tags API). They stay open in the steps file's stub (issue #102 closed the same day).
