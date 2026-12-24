# Roadmap Steps, phase 2: the finished steps

Status: archive of the phase 2026-10-29 to 2026-12-24 (steps 12-31): the finished steps in step order, then, under
"The phase's end", the steps that were still open on its last day.
Scope: each step's full text as it stood when it closed: its plan, progress lines and gate results.
Purpose: the active `docs/roadmaps/roadmap-0-steps.md` keeps a header, a Result line and a pointer here per
finished step. When the phase ends, the rest of that file joins this one and the numbering continues.

---

12. [DONE 2026-10-29, 12.4 included] Check: does everything still work after the refactors? (issue #74, closed)
   12.0 Code review of the tree after 11g, 11i, 11j and the OTA work (owner 2026-10-29). PC.
   12.0.1 Its fixes. PC; board-relevant ones confirmed remotely.
        12.0 done 2026-10-29: four reviews, docs/research/code-review-2026-10-29.md (1 high, 9 medium, ~25 low). Owner:
        OTA gets a shared token, SEQ FREQBAND goes, a new image gets a reboot deadline before it confirms. Batches:
        OTA / WiFi, limits, Analyzer, low and dead code.
        12.0.1 batch 1 (OTA / WiFi, af49504) 2026-10-29: H1, M1-M4, L-OTA1-4 fixed; OTA needs token= (OTA_TOKEN in the ignored
        secrets header), a new image reboots if unconfirmed at 60 s; host gate green, compile only: board check open
        (an OTA round trip with and without the token, a failed OTA while a Node sounds).
        12.0.1 batch 2 (limits, 99210dc) 2026-10-29: M7, M8, L1, L3, L4, L5, L14, L15, L17 fixed; T2h byte-identical (the
        L5 / L3 edges do not occur in the corpus); host tests for the 8-bin wrap, the clamp, plan_check, hop lists.
        12.0.1 batch 3 (Analyzer, b6a5360) 2026-10-29: M5, M6, L12, L13 (SEQ FREQBAND and freqband= removed), L16 fixed;
        host gate green; board check open (a SEQ run's trial sources, RAW refused during SEQ, SEQ REPORT).
        12.0.1 batch 4 (low and dead code) 2026-10-29: L2, L6-L11, L18-L22, M9 fixed (RB emit accepted lost gate=, the
        boot profile print lost the two unused fieldState activity thresholds, NET ERR outbox_full, OTA token hidden
        in NET echoes; soakcycle / bandsweep re-send setup to a Node that resets). All 12.0 findings done; host gate
        green each batch, T2h byte-identical; board checks open (12.1).
        12.0.1 done 2026-10-29 (af49504, 99210dc, b6a5360, ba34561 + the OTA_TEST_HANG switch): checked on the boards
        over WiFi (bench/sessions/2026-10-29-step12-reviewfixes): token refusals, H1 (a failed OTA while sounding
        leaves the Node working), RAW / tries refusals, the 60 s reboot deadline rolls back a hanging image.
   12.1 Sanity check bench test (content TBD with the owner; candidates: tools/bench/nodecheck.py, analyzerab.py,
        one soakcycle room check, an OTA round trip). Remote.
        12.1 done 2026-10-29 (bench/sessions/2026-10-29-step12-sanity): nodecheck 27 / 27 (after waiting for each
        SELFTEST's end instead of fixed times), the Analyzer set identical to 184c72c's, an OTA round trip with token.
   12.1.1 The quiet gate's thin margin: boots in a noisy moment (all boards rebooting together after an OTA) miss
        "smooth < 400 for 1 s within 8 s"; median 108, p90 ~300, bursts to ~490; 15 / 15 in a quiet moment. No
        functional effect (the Node runs on the warmup rebase), SELFTEST's quiet_boot reports FAIL. Owner 2026-10-29: (b),
        the gate gives up after 20 s instead of 8 (the threshold stays): the second rebase is the one that catches the
        settled mic offset (E1: -260 at the 2 s warmup, +596 one second later).
        Done 2026-10-29 (053e00b): a group reboot by NET * OTA, all three Nodes through the quiet gate; offset shifts up
        to 1,430 counts between the two rebases (bench/sessions/2026-10-29-step12-sanity).
   12.2 [DONE 2026-10-29, c0b002c, checked on E4 by OTA] SELFTEST's own_chirp_suppressed on a silent Node: SKIP, not FAIL (it only requests chirps with outputs on;
        bench/sessions/2026-10-29-step11i-nodecheck). Remote.
   12.3 Docs pass: research notes and roadmap items whose status lags (freertos-tasks, scalar-detector-extensions,
        frequency-drift-detection, frequency-tuning-sweep, unproven-assumptions-audit, acoustic-test-suite,
        tonalpulse-scalar-target; NODE-017, DET-011). PC.
        12.3 done 2026-10-29: research statuses checked against the repo and brought up to date (freertos-tasks,
        scalar-detector-extensions, frequency-drift-detection, frequency-tuning-sweep promoted / done; the audit's
        items marked done, carried or superseded; acoustic-test-suite's open points answered or step 15;
        tonalpulse-scalar-target superseded; done lines on soak-24h, code-standards-read, the 2026-10-25 review;
        the README index); roadmap items: DET-011, DET-013, OUT-005, BEH-005 done (5b), DET-001 closed (8b),
        NODE-004 done (11i), NODE-017 the long Node runs, NODE-012 -> step 15, DET-012 / DET-014 / DET-016 /
        DET-018 / BEH-006 / BEH-007 / OUT-006 / PAR-013 pointers, the "As of" and "Current focus" blocks;
        implementation-status.md rows (47 params, 132 + 22 + 9 host tests, OTA with token, the mode layer,
        clang-format CI, D2.7 / D2.9 done). Docs only.
   12.4 [DONE 2026-10-29, 5f1aa75] The readability pass: docs/research/readability-measures.md, all of it (owner 2026-10-29). Pass doc
        docs/refactors/archive/readability-pass.md (12.4.1 the tracked set, 12.4.2-3 detector and Behavior state, 12.4.4-5 the
        two Analyzer giants, 12.4.6 the reporters, 12.4.7 the report twins, 12.4.8 citations, 12.4.9 owns blocks).
        Issue #83 (opened by another session as "12.5"; integrated here, closed). PC, with remote output checks.
        Gate: every item host-gated (T2h byte-identical); on the boards (OTA) the same keys, results and RAW rows,
        nodecheck 26 / 26 (bench/sessions/2026-10-29-step12.4-readability). Pass doc archived.
        Leftovers (owner 2026-10-29, judged): 12.4.10 RAW mode=both with a pre window fails its allocation (do now);
        handleSequencePending (CCN 54, trial attribution, M5's area) only together with step 13's Analyzer work; not
        worth it: applySeqStartToken (a flat token ladder), the host replay functions, I2sToneOutput::renderBlock
        (sound path; only with an output change), building 09e747e alone, an Emitter recheck (no Emitter code changed).
   12.4.10 [DONE 2026-10-29, b9f19f6] RAW mode=both with pre failed its allocation (the pre ring beside 6,000 rows
        did not fit the heap). The pre ring now lives in the front rows of the one capture buffer, rotated at the
        Emitter's start (swapping the allocation order, fb58e8f, only moved the failure). Analyzer remote: both_hop
        captures, ring wrap in time order (bench/sessions/2026-10-29-step12.4-readability, raw_after_12410).
   Gate: the review's findings fixed or carried with a reason; the sanity check green on the boards.

14. [DONE 2026-10-29] Understand chords: what several Nodes sounding at once does to detection. (issue #76, closed)
   docs/research/polyphony.md Part A checks 1-3 (host mix of 2-3 trains at 0 / 3 / 6 / 10 dB and 0 / 10 / 30 ms; RAW
   captures at rotations 1-4; one bench cell with two triggered Nodes), E003's open threads, E002's other rotations.
   PC and remote. Owner 2026-10-29: a chord counts as several heard trains (for 16); 14 finds what the detector
   reports for one.
   Done (lab E003 phase 2; bench 2026-10-29-step14-rotations, -chordcell; tools chordmix.py, chordcheck.py): chords
   within ~100 ms count as ONE train (valid 95 %, 100 % with 6 dB between voices); answers 120-220 ms apart are both
   lost (merged past max_duration_ms 300; since 14.0 at 450 they count as one train); from ~230 ms two. For 16: the
   detector cannot supply "several trains" for a chord. Check 2 (a free-run field readout) was not run: the
   bench cell answered the same question.
   14.0 [DONE 2026-10-29, 8c8cdf5 / 915f564] Max duration 450 (owner: "Maxduration"): the blind window closes;
        history 576 ms, bin track 1024; decisions/2026-10-29-max-duration-450-for-chords.md.
   14.1 [DONE 2026-10-29, b006c00] Review of the changes since 12.0.1 (three reviewers: max duration 450; tone gain,
        Emitter level= / att=, RAW ring; the 12.4 refactors and bench tools). Fixed: detection restarts clean after
        the Node's own emission (the own ring-down could open an occurrence that absorbed a reply and was answered
        after refractory, possible since 450); a cancelled train's gain left on later tones; SEQ refuses a PULSES
        line over 95 characters; att= checks; chordcheck silences the listener; the scripts restore the boards on
        any exit. The 12.4 refactors: no behaviour change (428 printKeyValue pairs replayed byte for byte). Noted,
        not fixed: an occurrence spanning the own-emit gap inflates its duration (now dropped by the restart);
        BinShape's run diagnostics can truncate on a chord; the SEQ settle margin for a 450 ms occurrence is 40 ms.
        Boards: chord +150 / +200 ms now one train (was lost), nodecheck 26 / 26
        (bench/sessions/2026-10-29-step14-review). The Nodes had 300 stored: 450 PARAM SAVEd on E1 / E4 / E5.
   14.2 [DONE 2026-10-31] Deep review fixes (docs/research/code-review-2026-10-30.md: six areas, no High, 15 Medium, ~35 Low).
        Host-built and gated while the soak ran; flashed after it (the owner stopped it at 11 h, 2026-10-30). First: the sample-clock backstep
        that can drop a whole train (D-M1), the shape look-back that lets a tone after a train pass (I-M-A), the
        rest / budget / idle holes in Behavior (B-M1..3), the Emitter's cancel ramp (O-M1). Behaviour-changing fixes
        (I-M-A, B-M1..3) move the baseline: board check and a short soak after.
        2026-10-30: every Medium fixed and host-gated (d53a881, e3b8ea1, 891c722, e24e175; T2h byte-identical,
        host 138 / 138), the useful Lows too (9f827c2, 6b18b2f); deferred ones placed in the review note. Next: OTA
        to all five after the soak, nodecheck, the Analyzer A/B and RAW sets, the chord cell, then a short soak.
        Soak stopped 2026-10-30 20:55 after 11 cycles (owner: "bestehe nicht auf den 48h"): no reset, 0.5 / 0.35 FS
        and hops 4 + 5 lost 110 / 110, the edge steps (0.21 FS, hops 2 + 3) all or nothing per hour, music 0
        verdicts (bench/sessions/2026-10-30-step14-soak47b, lab E005).
        2026-10-30 board check on a5193220 (bench/sessions/2026-10-30-step14.2-boards): all five by OTA; the Nodes'
        stored old triggers (rest_after 4, budget 6, rest_ms 5000) set to the new defaults and saved; nodecheck
        27 / 27 with its answer check split for the level automaton (level on: every train decided; level_max 0:
        10 / 10 answered); Analyzer A/B and RAW unchanged against 12.4's set; chord cell as 14.1 (chordcheck and
        soakcycle's chord check now run the answerers with level_max 0). Short soak running, 10 h from 21:29
        (bench/sessions/2026-10-30-step14.2-soak10).
        Closed 2026-10-31: the short soak was stopped after 2 cycles for step 17's build, which carries every 14.2
        change; its 8 h soak (2026-10-30-step17-soak8) is the soak for both (no reset, music 0, chords as 14.1).

16. [DONE 2026-10-31] Build BEH-008: answers follow the field level (the level automaton). (issue #78)
   roadmap archive/roadmap-changelog.md BEH-008, decisions/2026-10-29-answers-follow-the-field-level-automaton.md,
   field-activity-response.md. PC first (test_behavior_level; native-fieldsim with the matrix from 15), then the desk
   (step 6's protocol against 2026-10-22-step6-trial and 2026-10-26-soak24-shape-b). Changes what the nodes do: the
   baseline moves with it. A chord counts as several heard trains (owner 2026-10-29).
   16.1 [DONE 2026-10-30] The automaton in ResonantBehavior, host-tested (test_behavior_level, 9 tests with a scripted
        random source): level from the verdicts (FieldState no longer read), p = (level + 1) / L for the answer and
        the yield, rest at L, decay, answer jitter; behavior.level_max / level_decay_ms / answer_jitter_ms (L 6,
        2 s, 2 s; rest_ms 8 s; the old triggers default 0; level_max 0 = off). A chord counts its trains by the
        occurrence's duration, 1..3 (owner 2026-10-30, from step 14: a merged chord reads ~430 ms). Order as in
        tools/sim/fieldramp.py: the train is counted, then drawn against p, so the first train heard is answered with
        2 / L (the research note's text says 1 / L: owner question). Deploying: the Nodes have the old triggers and
        rest_ms stored (PAR-018), so set and PARAM SAVE the new values on each board.
   16.2 [DONE 2026-10-30] native-fieldsim: N real Behaviors through a fake channel (step 14's chord rules, a hearing matrix:
        the desk's for now, the tryout room's from 15), nodegroup.py's metrics, against tools/sim/fieldramp.py.
        Results: research/field-activity-response.md "native-fieldsim". Every chain ends, never near 100 per minute;
        chords late above 25 % and the first answer after 1 s cannot both be met by one jitter window, fixed or
        shrinking with the level. Owner 2026-10-30: a 3 s window shrinking with the level, and 1 in 6 for a quiet
        node's first answer (offset 0); now the shipped defaults (decision amended). Desk sim with them: 65 % of
        idle calls swell, chords 3 % -> 15 %, first answer after 1 s in 58 %, every chain ends.
   16.3 [DONE 2026-10-31] The desk: five Nodes free, step 6's protocol
        (bench/sessions/2026-10-31-step17-desk5, run with 17's build). Hearing matrix 18 / 20; quiet and with
        speech and music 30 min each: every chain ended within 30 s (80 / 80, 88 / 88; max 11-13 s), at most
        19-21 per minute, 0 answers without a call before them (noise started none); a third of step 6's
        emissions, chains of median 1.3 s. Missed: step 6's time to quiet (a 15 s silence within 30 s of a
        start), 43 / 100 and 42 / 113 against 80 %: idle calls (80 in 30 min) mostly go unanswered at 1 / 6 and
        the next node's call comes first. Owner 2026-10-31 ("16 fertig"): chains ending within 30 s is the mark
        (decisions/2026-10-31-chains-end-replaces-time-to-quiet.md); step 16 closed.

17. [DONE 2026-10-31. Was due 2026-12-06 (owner 2026-10-30)] Build BEH-009 parts 1-2: wider band 2950-4700, a base bin per Node, the glide. (issue #79)
   roadmap-behavior.md BEH-009, decisions/2026-10-29-wider-band-base-bin-per-node.md. PC first, then the desk.
   Glide: one bin per own answer (owner 2026-10-29, as the decision says); the desk model converged slowly with it,
   so 18 watches whether the field settles on a shared base. Includes the node-structure
   question whether the composer applies the band.
   17.1 [DONE 2026-10-30, host] The band 2950-4700 (8 bins); the train climbs 5 bins from the node's base bin
        (output.hop_rotation, now 0..3, lowered when too high; no wrap, so a narrowed band climbs once); roster
        E1 0, E4 3, E5 1. T2h re-recorded: only the replay's band line differs, every verdict on the 5-bin
        fixtures the same (bench/sessions/2026-10-30-step17-band8). Boards: the stored output.hop_rotation wins
        (PAR-018), so set it per Node after the OTA; the Analyzer's per-base hop10 set is the gate's board part.
   17.2 [DONE 2026-10-30, host] Behavior owns the base bin (seeded from output.hop_rotation: the roster, else the
        MAC; a stored or set value over it), the verdict carries the heard train's lowest bin (OccurrenceShape
        lowestBinHz -> OccurrenceVerdict primaryLowestBinHz), each answer glides one bin toward the base last heard,
        the level's rest scatters it (uniform over the bases: the scatter range the decision left open). The Node
        composes from Behavior's base. test_behavior_base (6), the shape test's lowest bin; host 154, T2h
        byte-identical to 17.1's. native-fieldsim: the glide pulls chains onto fewer bases (desk ~1.7 against ~2.3
        distinct at a chain's start), the rest's scatter spreads them at a chain's end (field-activity-response.md
        "The base bin's glide"). Kept: the shape rule's wrap allowance (trains no longer wrap; dropping it is a
        detection change for its own commit, with T2h).
   17.3 [DONE 2026-10-31] The desk: the decision's gate (hop10 per base bin >= 9 / 10, chirp rejected, music 0,
        the Node battery), then the glide on five Nodes.
        2026-10-30 evening (bench/sessions/2026-10-30-step17-band8, desk/): all five by OTA, the Nodes to 13902862
        (a base clamped on a narrower band now re-seeds when the band widens; the Nodes had band_high_hz 3950 stored,
        set to 4700 and saved, bases 0 / 3 / 1 saved). Analyzer hop10 at bases 0..3 10 / 10 each, chirps 3200 / 4450
        10 / 10 rejected; nodecheck 26 / 27 (E4's quiet_boot after a reboot in a loud moment; again after a reboot:
        PASS); the glide on E1 one bin per answer toward the base heard. Overnight soak with music each hour
        running (2026-10-30-step17-soak8, 8 h from 23:22). Then the five Nodes free.
        2026-10-31 soak: 8 cycles, no reset, music 0 verdicts, 0.5 / -3 dB 80 / 80, chords as 14.1; -6 dB 54 / 80
        because the room's comb moved at 22:00 the evening before (3450 Hz -7 dB, 3950 Hz +11 dB on the Analyzer;
        RAW in 2026-10-31-step17-margin-drop), not the build (lab E005). Next: the five Nodes free.
        2026-10-31 five Nodes free (16.3's session, 2026-10-31-step17-desk5): long chains (6+ trains) end on one
        base in 92 % quiet and 74 % with music (distinct bases 1.5 -> 1.1-1.3 from a chain's start to its end;
        tools/bench/basechains.py). The decision's gate met; step 17 closed.

19. [DONE 2026-10-31. Was due 2026-12-06 (owner 2026-10-30)] Explore range: frequency hearing radius, a band per Node. (issue #81)
   BEH-009 part 3; field-activity-response.md Part 2 "What to measure" 1-2. Remote and PC. Ends in a decision between
   this and OUT-006 (8a).
   19.1 [DONE 2026-10-31] The frequency hearing radius on the Analyzer: a 5-bin window, the Emitter's train shifted
        -5..+5 bins, 10 trials each (bench/sessions/2026-10-31-step19-hearing-radius). +-2 bins heard 10 / 10 (3 of
        5 bins inside, the shape rule's medium); -3 seen and rejected with a weak 2-bin shape (the train's end
        inside: a lenient listener knows where the sender is); +3 and +-4 too short; +-5 nothing.
   19.2 [DONE 2026-10-31] native-fieldsim with a band per node: each node's 5-bin window wanders while it hears nothing, moves toward
        a train heard at its edge, scatters at the level's rest; hearing = acoustic matrix and the measured radius.
        Rendezvous time, cluster formation, the wander rule (a random position or a step), against the shared
        band with the glide (17). PC.
        Done: --bands random|step|none and --scatter BINS (BehaviorGateConfig::baseScatterBins, 0 = anywhere, the
        default; a config, not a param). Bands per node hold together when the rest scatters by one bin: 88-96 % of
        the pairs within reach, chains and ignition as on the shared band, the group's band drifting across the
        octave; with the scatter anywhere only 47 %, without the wander 27-31 % (field-activity-response.md "Bands
        per node in native-fieldsim").
   19.3 [DONE 2026-10-31] The owner's decision: bands per node ("A";
        decisions/2026-10-31-bands-per-node.md), scatter one bin; OUT-006's low tone not now.
   19.4 Build it: the verdict carries the heard train's highest bin too (the direction of a sender below: the
        bank's peak never lands on a guard bin), Behavior reads the heard window from lowest and highest, wanders
        before an idle call when it heard nothing, scatters one bin; the Node's band-per-node mode (params: on / off,
        the range) applies the window to the detector live and plays the train on it; native-fieldsim on the same
        hearing model. Host-tested.
   19.4 [DONE 2026-10-31, host] cef23f87: the verdict's highest bin, Behavior's heard window and wander, the Node's
        band-per-node mode (behavior.band_per_node, band_range_low_hz / high_hz, base_scatter_bins); native-fieldsim
        on the same hearing model (83-95 % of pairs in reach with scatter 1). Host 157, T2h identical.
        1 kHz (owner 2026-10-31; bench/sessions/2026-10-31-step19-1khz): the train heard 10 / 10 on 700-1700,
        950-1950, 1450-2450 (louder than at 3-4 kHz), 85 / 90 under music on 950-1950, 0 valid verdicts from music
        on the Nodes; native-fieldsim with the range 950-4950 (13 positions) holds as 2200-4950 does. Owner
        2026-10-31: "950" (behavior.band_range_low_hz default 950; the decision amended).
   19.5 [DONE 2026-10-31, two findings for the owner] The desk: five Nodes free with bands per node (950-4950,
        scatter 1, live; bench/sessions/2026-10-31-step19-desk5-bands). Quiet and with music 30 min each: every
        chain ended (105 / 105, 96 / 96), at most 19 / 14 per minute, windows glide and wander as designed.
        Findings: (1) quiet, the field split into a low group (950-2200) and high nodes (3450-4950), 66 % of the
        pairs within reach (with music the whole field stayed low, 94 %): a group that hears itself never wanders
        and a one-bin scatter does not bridge the gap; (2) on the lowest window (950-1950) male speech made one
        valid verdict that started a chain, once in 2.5 node-hours (0 on the shared band). The mode stays off by
        default (behavior.band_per_node 0) until the owner's call on the low edge and the split.
        Owner 2026-10-31 ("3"): leave the range and the wander as they are and judge both in the room (step 18);
        step 19 closed.

22. [DONE 2026-11-01] DET-020: the band bank's update interval. (issue #87)
   roadmap archive/roadmap-changelog.md DET-020. The bank recomputes every 4 samples; one compute on the 8-bin band costs ~108 us,
   ~43 % of the CPU (bench/sessions/2026-10-31-band-update-board); the replay keeps every verdict at 8 / 16 / 32
   (2026-10-31-band-update-replay). 22.1 the Node's loop at 4 and 16 (a profiling build); 22.2 N = 16 as the default,
   T2h re-recorded; 22.3 the edge cases on the board (margin ladder, chord cell, music); 22.4 a soak.
   Gate: the Node's CPU saving measured, every edge case as at N = 4 or the difference explained, a soak cited.
   22.1 [DONE 2026-11-01] The Node's per-sample path 34.6 us at 4, 15.7 us at 16 (25 % of the budget), longest block
        4.5 -> 2.0 ms, no dropped buffer (bench/sessions/2026-11-01-step22.1-node-cpu; RB STATUS audio.us_per_sample).
   22.2 [DONE 2026-11-01, 02e6a24] 16 by default (FREQBAND_UPDATE_EVERY_SAMPLES; the Analyzer follows); T2h
        re-recorded, every verdict as at 4 (2026-11-01-step22.2-update16); the replay compares with a board's
        recorded columns at the capture's own interval.
   22.3 [DONE 2026-11-01, one finding for the owner] The ladder 4 and 16 interleaved: equal from 0.5 FS to -6 dB and
        on the two hop cases; -7.5 dB 43 / 50 at 16 against 50 / 50 at 4, all coverage_too_low (74-76 ms against the
        80 minimum; 83-84 at 4). Chord cell and music as at 4 (2026-11-01-step22.3-edges). Owner 2026-11-01 ("1"):
        keep 16 and the ~0.5 dB at the edge (decisions/2026-11-01-band-update-16.md).
   22.4 [DONE 2026-11-01] The soak, 8 h on 02e6a24 (2026-11-01-step22.4-soak8; the tools' 8-bin band): 0.5 FS to
        -6 dB 80 / 80 each, -7.5 dB 30 / 80 (all coverage_too_low, the accepted edge), hops 4 + 5 80 / 80, chords
        answered in every cycle, music 0 verdicts, no reset. Gate closed.

31. [DONE 2026-12-20, closed on the room runs of 2026-12-19 (owner)] Build BEH-013: firefly sync, a clock per node that heard trains advance. (issue #103) PC,
   then the room by OTA.
   Where: a Behavior rule set in the Node, picked by behavior.firefly, not a mode
   (decisions/2026-12-19-firefly-a-behavior-in-the-node.md). Design and the desk model: docs/research/firefly-sync.md.
   Evidence before the build (bench/sessions/2026-12-18-short-call/notes.md): the short call S4flat
   (output.hop_trill_pulses 4, output.trill_swell_pulses 0, ~165 ms) reaches neighbours 83 / 25 / 9 % at 1 / 2 / 3+
   steps with minimums 30 / 30 ms, at 2750 Hz; its onset lag is 64 ms median at one step (the long call 172 ms); one
   peak onset table (2026-12-11-room-reach/pitchcal7_thr.json) serves both calls; a held-level calibration was tried
   and ruled out.
   31.1 FireflyClock in src/behavior/ with host tests; ResonantBehavior drives its calls from it when
        behavior.firefly is 1; the behavior.firefly_* params (the registry's limit raised); 0 leaves the answer
        automaton unchanged. Every env builds, the host suites pass.
        Built 2026-12-19 (744a42b7): src/behavior/FireflyClock.h (header-only, the desk model's pulse, wake and excited
        clock), ResonantBehavior picks it by behavior.firefly; seven params appended (behavior.firefly,
        firefly_period_ms 2000, firefly_spread_pct 2, firefly_coupling_pct 15, firefly_awake_periods 3,
        firefly_dark_ms 15000, firefly_wake 0 join); kMaxParams 96 -> 112, which also brings back the three
        light.idle_dip_* params the cap had refused since the onset table's seven points (the Node registers 106
        now; test_param_commands checks the fit). Host suite test_firefly_clock (15 cases). RB STATUS firefly.*,
        RB verdict clock= / phase=, decisions clock_woken / clock_advanced / clock_aligned / clock_dark, calls
        source=firefly. Choices left to the room: the clock's call glides the base like an answer; the idle call that
        starts an asleep clock is the idle call as configured (with an announcement, if on, the train comes
        announce + gap after the clock's zero); a clock completion while the node is busy is skipped, the beat kept.
        2026-12-19: 161f15e7 (31.1 plus the static-DRAM fix) on R2-R12 by OTA, R7 included and up past 5 min; stored on
        each (owner 2026-12-19, firefly off): the short call, minimums 30 / 30, preset B's 550 / 1200, the onset table
        (R7 none: left out of the calibrations); bench/sessions/2026-12-18-short-call/storeall_2026-12-19.log.
   31.2 In the room: the Node image by OTA on R2-R12, the short call and the clock live (nothing stored), chains
        watched with the field timeline. Targets come from watching it (research note, "Targets").
   Gate: 31.1 green on CI; in the room the clock locks neighbours and every chain ends, logged in a bench session.
        2026-12-19 evening (room, all twelve on f62a763b, the clock live, nothing stored; bench
        sessions/2026-12-19-cr-new-detection, notes "Firefly" and the firefly_* logs): tryout-firefly-rc1 (the firmware
        defaults, join wake, 2750 Hz, the short call): 12 nodes within 256 ms 8 s after the first call, unison to about
        35 s (spread 75-320 ms), then the beats scattered and the field never fell silent (longest silence 2.0 s in
        3.4 min); a slow drift-and-resync on its own. Owner: "goes to sync really fast, then loses sync and drifts ...
        also doesn't stop." Coupling 30 % and awake 3 kept by ear (tryout-firefly-rc2); the random wake syncs slower,
        no full unison, no end (tryout-firefly-r-rc1); spread 1 % and coupling 40 (tryout-firefly-rc3); a 600 ms clock
        (tryout-firefly-fast-rc1). The desk model's coupling threshold held (+-2 % needs about 30 %); its excited clock
        did not end the chains in the room. The sync figures were read from the events files by hand; no kept script
        computes them yet (docs/research/drift-review-2026-12-20.md, O2). The onset lags above are the figures before
        the R12 click fix: 54 ms (short call) and 158 ms (long call) at one step after it
        (bench sessions/2026-12-18-short-call/notes.md, "R12's 1.1 s onset lag was the measurement").
   Gate result 2026-12-20: 31.1 green on CI; in the room the clock locks all twelve within 8 s, but chains do not end
   (the gate's second half not met). Owner 2026-12-20: step closed on these runs; an ending, or a drift and resync
   on purpose, is a new step after the takedown if wanted. BEH-013 to the roadmap archive.

---

## The phase's end, 2026-12-24

The tryout closed the phase. The owner took the plan of docs/research/next-phase-2026-12-24.md, with what happens to
each open step ("yes, make it the official roadmap"). Nine steps close below; 20, 26 and 27 stay deferred and 23
goes on inside step 33, their texts here as they stood.

13. [DONE 2026-12-24, closed with 13.1 open: speaker or mic goes to step 39] Understand the margin: how much headroom the hop train has on the desk. (issue #75)
   docs/research/distance-range.md test 1 (level ladder: hop10 at 0.5 / 0.35 / 0.25 / 0.18 / 0.12 FS, 20 trials) and
   docs/research/room-comb-and-margin.md ("What would settle", 3: hops attenuated by 15 dB, count hop10); host: does
   Strength16 follow the weakest or the mean hop (the 132 sweep captures, sweepbins.py). Remote and PC.
   13.0 [DONE 2026-10-29, a9b7e99] The Analyzer prints the shape facts: SEQ_EXPLAIN shape.applicable / distinct / up /
        other / runs / first_hz / last_hz / class (the docs pass found no step carried it). Checked on E2 by OTA: hop10
        5 bins, 4 up, strong; a 3450 Hz chirp 1 bin, class none, rejected by shape.
   13.1 Speaker or mic: the 3500-4500 Hz hump with the Emitter swapped (room-comb open questions). On site, on a
        November room day with a few nodes.
   13.2 [DONE 2026-10-29, 0e8b3bd] Level ladder at 79 cm (one spot): 20/20 to -3 dB, 11/20 at -6, 0 at -7.5; the amp
        class fails first. Emitter PULSES level= / att= added for it (forwarded by SEQ start).
   13.3 [DONE 2026-10-29] Per-hop attenuation at 0.5 FS: any one hop lost costs nothing; two lost pass only at an
        end of the train (1 + 2, 4 + 5), in the middle they fail (2 + 3 shape step rule, 2 + 4 duration).
   13.4 [DONE 2026-10-29] Strength16 follows the loudest hop (the strongest bin's peak), by the code and 13.3.
        All three: docs/lab/experiments/E005_margin.md; bench/sessions/2026-10-29-step13-levelladder, -hopatt.
        Still to do on site: 70 / 110 cm and a second spot for the ladder.
   Gate: the margin in dB and in hops at the operating point, in a lab note.
   Gate result 2026-12-24: margin measured at one spot (docs/lab/experiments/E005_margin.md); the room replaced the desk as the reference.

15. [DONE 2026-12-24, closed on the tryout's measurements; 10-30 cm and a breadboard node were not measured] Understand the room: the tryout room (5 x 6 m, 1 m spacing). (issue #77) On site.
   Hearing matrix strict and lenient (tools/bench/hearmatrix.py; field-activity-response.md "Measure first"), reach
   (distance-range.md test 2), the near end at 10 / 20 / 30 cm (test 4, a quick check), the room's floor and
   self-echo against the suppression windows (test 3), the
   per-pair acceptance check (room-comb-and-margin.md "Consequences"). Takes over step 5h's open cells and
   NODE-012's next cell. On today's band; the band of 17 is measured again in 18.
   Owner 2026-11-06: on November room days with the Emitter, the Analyzer and two or three Nodes, not all of them;
   one breadboard node among them, so the fallback's level against a stripboard node is known. The matrix and the
   margins per position are what 18 sets its params from.
   Gate result 2026-12-24: who hears whom, reach, floor and reverberation measured in the room (bench/sessions/2026-12-11-room-reach,
   2026-12-20-room-baseline; docs/lab/2026-12-21-tryout.md).

18. [DONE 2026-12-24, closed; the open defaults (band per node, the range's low edge) go to step 37] The field with all nodes in the room: BEH-008 and BEH-009 with up to ten, the new baseline. (issue #80) On site.
   The hearing matrix on the new band, step 6's pass marks, the chains' shape.
   With a band per node too (behavior.band_per_node 1, base_scatter_bins 1; decisions/2026-10-31-bands-per-node.md):
   does the field split into groups that never meet (the desk: low and high, 66 % of pairs in reach), and does the
   room's speech or music start chains on the lowest windows (the desk: once in 2.5 node-hours on 950-1950)? Then
   the owner sets the mode's default, the range's low edge, or a wander inside a group.
   Owner 2026-11-06: the room with all nodes opens 2026-12-07, so this is the step with every node of the
   performance (21): the baseline at ten, the margins set by PARAM only from 15's matrix (DET-019 as a tuning pass
   comes after the performance), the code frozen since 24.
   Gate: every chain ends in the room with all nodes; the band-per-node default and the range's low edge set, which
   closes BEH-009; a bench session cited.
   Gate result 2026-12-24: twelve nodes ran as one field for two weeks; bands per node ran in the room, no default set. The single-field
   presets' chains end; fine shift hardly rests (docs/lab/2026-12-21-tryout.md, "Preset logs"). BEH-009 stays open.

20. [DEFERRED 2026-12-07, after the tryout (owner, issue #102); was RUNNING from 2026-10-31] Echo room and Whispernet in the tryout room: one OTA
   each. (issue #84)
   Order (owner 2026-10-30, later the same night): 17 and 19 first, both due 2026-12-06 (built and checked on the
   desk); echo and whisper are nice to have, worked on when 17 and 19 leave room (PC time beside their bench
   days), and the first to drop. Superseded: "20 ahead of 17 and 19" (set earlier the same evening).
   roadmap-echo.md ECHO-001 (the echo room: a clap answered by a replay of a clip), ECHO-002 (Whispernet, layout 1:
   a whisper through a gated delay line), ECHO-003 (the switch: NET OTA in and out, params, WiFi).
   docs/research/echo-room.md, docs/research/whispernet.md (owner 2026-10-30: both "deserve a slot in the tryout";
   "on location it's just a firmware update").
   Target 2026-12-13 for both modes (owner 2026-10-30); the plan with estimates, conditions and risks in
   roadmap-echo.md "Plan to 2026-12-13". Its conditions: 20 ahead of 17 and 19 or in a parallel session; two site
   days between about 12-01 and 12-12; the 48 kHz go/no-go in week one.
   20.1 ECHO-003 first, on the bench (11-02 .. 11-06): the 48 kHz env and the loop budget with the dropped-buffer
        counter, the OTA round trip Node -> echo -> whisper -> Node, stored params across modes, WiFi for the site.
        Remote. Decision: 48 kHz or 24 kHz.
        2026-10-30, PC part: esp32dev-echo (src/modes/echo/EchoApp, the shell: mic block, envelope, 500 ms int16
        ring at 48 kHz, 8 DMA buffers = 21 ms, radio up, OTA; ECHO STATUS prints dropped buffers, pass and block
        times, the heap) builds in CI, static RAM 48.5 KB (the Node 97 KB); NetGateway moved to src/net/; the radio
        carries ECHO; the band window follows the rate (64 at 16 kHz, unchanged; T2h byte-identical, host 148 / 148).
        Board part 2026-10-31 (bench/sessions/2026-10-31-step20.1-echo48k): E5 Node -> echo shell -> Node by NET OTA
        from E1, both images confirmed, the Node's stored params unchanged (50, stale 0). At 48 kHz with the radio
        up: 0 dropped DMA buffers quiet (600 s), with TONE (120 s) and with radio traffic (121 s); loop pass mean 77
        us, max ~1 ms of the 21 ms queue; the ring leaves a 74 KB block. 48 kHz (the owner leaned to it 2026-10-30;
        2026-10-31 "keep going" after these numbers; one word changes it). Open in
        20.1: the whisper image as the round trip's third leg (with 20.3).
   20.2 ECHO-001 built, host-tested and checked on the desk (11-09 .. 11-20; the Emitter's pulse train as the
        click). PC, then remote. Decision: the echo room heard on the desk.
        2026-10-31, PC: CaptureRing (src/audio), the Clip request through SoundOutput / ChirpOutput / I2sToneOutput
        (clipEnvelope's ramps), AttackSlope and makeClapVerdict (src/detection), the echo shell wired: the scalar
        detector once per DMA block on the envelope, the echo room's Behavior values, the replay cut from the ring
        (no new SignalShape: the echo mode composes every answer as the clip, as the Node composes the train).
        test_capture_ring, test_echo_detection, test_sound_output +3; host 169.
        Reworked the same day (owner: the attack as an inspector in the inspection framework, "1"): InspectionTarget
        Attack / module AttackRise read FeatureHistory::riseTimeMs; the echo shell runs detector -> held occurrence ->
        OccurrenceInspector (its one-module plan) -> makeVerdict -> Behavior; FeatureHistory sized per build
        (FEATURE_HISTORY_BIN_MS / _STREAMS; the echo env 64 x 1 ms x 1 stream, ~2.7 KB; the Node unchanged, T2h
        byte-identical). AttackSlope and makeClapVerdict removed.
        Desk 2026-10-31 (bench/sessions/2026-10-31-step20.2-echo-desk; E5 by NET OTA, the Emitter's click): run 5
        answered 15 / 15 clicks (attack 3-6 ms, 12 replays, three declined by the level), rejected 10 / 10 swells
        (50 ms ramp), no dropped buffer; the music made 34 claps in 7 min (sharp onsets just over the onset level).
        On the way: the attack as 10 % -> 90 % of the peak, levels onset 1000 / release 700 / floor 300, the clip cut
        by the ring's index and copied once its tail is recorded, only valid claps printed. Open for the owner: answer
        music's sharp onsets or not (a higher onset / a minimum peak).
        Owner 2026-10-31: a minimum peak, permissive ("reacting to the unplanned is the point"); the echo room
        at 48 kHz, Whispernet at 24 kHz (~2 s delay); Whispernet's detector first on a synthetic whisper (the
        speech in bench_audio.wav and noise), real recordings later; site dates from the owner.
        The bench tools' Analyzer band moved to 2950-4700 (analyzerab.py, soakcycle.py; owner 2026-10-31): a new
        baseline for A/B sets and soak margins from here. Step 22 (the band bank's interval) comes before 20.3.
   20.3 ECHO-002 built, the detector tuned on recordings, the no-howl test with two boards facing each other, the
        desk check (11-16 .. 12-04; a recorded whisper, a loud control, a fan). PC, then remote. Decision: no howl,
        whispers answered, speech ignored.
        2026-11-01: the detector's modules on the host: LevelWindow (the loud bound) and Modulation (syllable rate)
        in the inspection framework, host-tested (test_echo_detection), native-echoreplay --plan whisper on the
        synthetic set: all 14 whisper phrases pass, fan, music, claps and male speech fail, 1 of 5 female speech
        phrases passes (under the loud bound): research/whispernet.md, "First host result". The provisional
        inspection of an open phrase built (EnvelopeRuntime::setProvisional, the detector's read-only open
        candidate, test_envelope_runtime); the gate modelled in native-echoreplay: whispers open it after ~0.3 s
        and pass whole, speech, music, fan and claps never open it. The delay line with gate bits built
        (GatedDelayLine, test_gated_delay, 96 KB at 2 s / 24 kHz); native-echoreplay --out-dir writes what
        Whispernet would play. The howl simulation (--loop-gain): no howl from gain 0.5 to 4, the loud bound
        shuts a grown replay within a round or two, the output silent 20 s on. Next: Behavior coupling and the
        24 kHz build (the Whispernet shell). Owner 2026-11-01: D per node, 400 ms .. 2 s
        (decisions/2026-11-01-whispernet-delay-per-node.md). The shell built (2026-11-01, compiled, not on a
        board yet): esp32dev-whisper, the echo shell at 24 kHz with Whispernet (src/modes/echo/Whispernet.*):
        the delay line streamed to the amp through a FIFO (SampleFifo, I2sToneOutput::setStream), WhisperGate
        on the provisional verdicts, the first pass of a phrase to Behavior (no wait, no jitter, suppression
        off), D from the chip id.
        2026-11-01 desk (bench/sessions/2026-11-01-step20.3-whisper-desk): the line fits (110 KB block free), the
        stream runs clean; levels ~20 dB under the synthetic scale, defaults set from the desk (onset 250, floor
        150, loud bound 900); at -35 dBFS whispers pass and speech, music stay out, the fan once at the threshold;
        two boards at gain 1 kept a chain going past 60 s, at 0.5 it ended with the whisper (default 0.5). Found:
        a Whispernet board could not OTA (16 KB largest block); fixed in 748efe15, which E1 / E4 / E5 (on the
        older images) need once by USB (done, owner's go). Owner at the desk 15:10-16:15 (same session): real
        whispers read flatter than synthetic ones, a timbre range (BandFlatness 0.15-0.40) and gain 64 (gain <= 16
        inaudible), the node deaf during its own playback (it answered itself at 64), soft edges (f3ddba37). Owner:
        "works, but unresponsive for a while after a replay"; rustling and chair casters still pass. Open: rustling,
        Behavior's pace for whispers, an adaptive floor, phrases longer than D. Boards on f3ddba37, on=0.
        Owner 2026-11-01 evening, after five boards as Nodes (a band per node) and as the echo room: all three modes
        work as a proof of concept, "not clean and beautiful". All three are to run as well as they can (a trial; no
        longer "the first to drop"). Next: identify every knob of the three modes and make it a param (ECHO-003 for
        the echo room and Whispernet, stored like the Node's), then tune by ear in short desk sessions; perhaps a UI
        that shows what runs (tbd). Power for the amps first (USB ports dropped at gain 128). Work paused until
        2026-11-03 evening (owner: token budget). Session: bench/sessions/2026-11-01-desk5-bands-7e4c.
        2026-11-04 (owner's 1, 3, 4, 5): the 41 h Node run read (2026-11-02-desk5-bands-long: no reset, no port
        drop, chains <= 9 s, the field drifting over the range, pairs in reach median 80 %); every echo-room and
        Whispernet knob a stored param (784f8dea, ECHO-003 round trip on E5); Whispernet's thresholds follow the
        room (6bc29584); the band range down to 250 Hz (a 300-1300 train heard 40/40, 2026-11-04-lowband);
        boardview.py shows what runs. Open: rustling against whispers (the click/rhythm idea did not separate on
        Sunday's recordings; clean labelled recordings needed, a mic at the desk), the field splitting into two
        groups, the echo chain with spread answers (after the amps' power).
        2026-11-05 at the desk with the owner (power: E1, E4, E5 on a power-only charger, later E2 too; E3 the
        silent USB gateway). Whispernet on E3 (2026-11-05-whisper-listen-e3): whispers and rustle passed about
        equally, listening while playing collapsed the canceller (ERLE ~2 dB); labelled C920 recordings
        (2026-11-05-labels-c920): a whisper adds 7-14 dB in 1.5-4.5 kHz and little below 700 Hz, every other noise
        12-21 dB there (research/whispernet.md; Whispernet "as time allows"). Echo room clapped by the owner
        (2026-11-05-echo-claps): clip cut at 300 ms, a chain's distortion builds up; parked for ECHO-004 (24 kHz,
        a damping per generation). The Node: the signal heard alone at every window and in short shapes
        (2026-11-05-node-listen), the owner's pick a 75 ms glide on 2000-6500 Hz, detection 70 / 60 ms after a
        two-board hit test and a false-trigger run (d03f7189, decisions/2026-11-05-short-glide-signal.md); the
        console by radio, node.radio_log (5fde053b, decisions/2026-11-05-radio-log-mirror.md); start chance and
        chain length apart, behavior.start_chance_pct (ca6714de, decisions/2026-11-05-start-chance-and-chain-
        length.md), level_max up to 500. Then one knob at a time on one window (2026-11-05-radio-log-lively): at
        start chance 85, level_max 200, jitter 1000, wait 0, chains median 25 emits, max 94; the run left on
        overnight. Open: ECHO-004, Whispernet's band check. The values became the Node's defaults on 2026-11-09 (below).
   20.5 [TODO, before 20.4; owner 2026-11-05] Param review: every param of the three modes, what it does, its unit,
        whether it still does anything, and whether its name says so; the annotated list in notes_manual.md,
        renames and retirements each with a decisions/ file. Issue #88, a sub-issue of #84 at the owner's request
        (an exception to the one-issue-per-step rule). Seen on 2026-11-05: level_max acts as the chain's length,
        start_chance_pct next to it and echo.level_offset as the old route, idle_announce_* is the call's lead-in,
        three windows after the own sound, answer_jitter_ms without effect at level_max 0, two triggers kept until
        retired. With PAR-018 (owner 2026-11-06): PARAM SAVE must not pin defaults it never changed, so the
        boards' stored params do not hide new defaults before the room.
        Progress 2026-11-06: owner answers in decisions/2026-11-06-param-review-owner-answers.md; the two old rest
        triggers and scalar_min_strength are gone (decisions/2026-11-06-retire-the-old-rest-triggers.md). The Behavior
        renames are built (the mapping table in the same decision). The plateau and the shrink
        are params (plateau_pct, spread_shrinks). The echo modes take the Node's names and start_chance_pct (built
        2026-11-06, mapping in the param-review decision; on the boards after a listening test).
        Progress 2026-11-09: the annotated list is in notes_manual.md ("Param reference (Node)"); PAR-018 is built
        (PARAM SAVE stores only what differs from the default, decisions/2026-11-09-save-only-what-differs.md); the
        overnight field is the Node's default set (decisions/2026-11-09-node-ships-the-overnight-field.md). Open: an
        annotated list for the echo modes' params (PARAM LIST shows them, the manual does not), and a PARAM SAVE on each Node board
        to drop the entries that equal the new defaults.
   20.6 [TODO, by 2026-11-27] Which mode the performance's demo puts first, Whispernet or the echo room (owner
        2026-11-06: open). Criterion: the one that triggers reliably and does not false-trigger in the room's
        November measurement (20.4) and in the whisper evaluation (27); the other stays a demo if it passes too (both
        are an OTA apart). A decisions/ file.
   20.4 The room, in two parts. November: the room's noise for both modes' thresholds, one board, a session per
        firmware. From 2026-12-07: the demo set up beside the field (18), the Node image back on every field node at
        the end. On site.
   Gate: 20.1-20.3 cited; on site each mode heard in the room, RAW captures and nodegroup's chain metrics in a bench
   session per firmware.

21. [DONE 2026-12-24, closed: twelve stripboard nodes in cases, on 12 V] Build the installation's nodes: a stripboard prototype, then ten boards and ten cases. (issue #85)
   roadmap-hardware.md HW-001 (the prototype on its own pinout, the lochraster_v1 board config, room for the second mic), HW-002 (ten
   boards, each nodecheck'd and in the roster), HW-003 (ten cases, one geometry), HW-004 (ten nodes in the firmware:
   roster entries, the field measured at five). Handmade, hands-bound (owner 2026-10-30); runs beside 13-20 on the
   owner's bench hours; the plan to 2026-12-13 in roadmap-hardware.md.
   21.1 HW-001 the prototype (11-02 .. 11-13); parts for ten ordered. Owner's bench.
        2026-11-13: R1 (board 1, lochraster_v2, ba8bcac2) passes tools/bench/nodecheck_one.py 24/24
        (bench/sessions/2026-11-13-nodecheck-one-r1); the layout drawing is the artifact listed in
        docs/hardware/boards.md. Open for the gate: parts for ten ordered (owner: on 2026-11-14, a day past the
        window; 21.2 starts when they arrive).
        2026-11-13: HW-005 done, the node's own radio does not reach its mic (no false onsets under traffic, the
        self-test's floor spikes with the radio off as well; bench/sessions/2026-11-13-hw005-radio-vs-mic/notes.md).
   21.2 HW-002 ten boards and HW-003 ten cases (11-16 .. 11-30). Owner's bench.
   21.3 HW-004: ten roster entries, the fieldsim at ten, step 18's node count named. PC.
   21.4 Every board over the bench, one at a time, stripboard and breadboard alike (owner 2026-11-06): USB flash, a
        roster line with its MAC, the stored params checked (PARAM load stored=), tools/bench/nodecheck_one.py (one board
        and the gateway on USB, owner 2026-11-13; nodecheck.py after a firmware change); one or
        two checked spares. 2026-11-30 is the fallback date: a stripboard node not checked by then is replaced by a
        checked breadboard node for the performance (decisions/2026-11-06-ten-stripboard-nodes-breadboard-fallback.md).
   Gate: ten checked nodes in the roster by 2026-11-30, on stripboard in cases or a checked breadboard node in place
   of one that missed the date; a bench session cited; the room steps in December run on them.
   Gate result 2026-12-24: R1-R12 in the roster, each checked (docs/lab/2026-12-07-rc2-batch-boards.md, 2026-12-10-second-batch-r8-r12.md;
   all PASS for board, mic and amp on 2026-12-19, bench/sessions/2026-12-19-as-left/asleft.md).

23. [RUNNING 2026-11-05: the PC parts of 23.0-23.3 done and on main; the board parts open] Review fixes 2026-11-05: CI, the
    OTA edges, the train unit, the echo host harness. (issue #89)
   docs/research/architecture-and-code-review-2026-11-05.md (four reviews at afea847d after step 20's echo, whisper,
   gateway and glide work: 2 high, 6 medium, 17 low; spec drift per item; the architecture read). Cut by the owner
   2026-11-05: one small step now, the rest deferred with triggers ("Review leftovers" below), since the echo code
   moves fast until the tryout.
   23.0 [DONE 2026-11-05, a6b0fee; CI run 415 green, 11 ESP envs] CI green again: esp32dev-gateway in the matrix (H2; its format half landed in 7c05d78 before this step); the NUL byte in
        AnalyzerCommandParse.h (L13), a refused ParamRegistry add printed at boot (L15), the replay's comments
        (L17); the stale lines in CLAUDE.md, implementation-status.md, notes_manual.md (D14). Gate: a green run on
        main with 11 ESP envs built.
        2026-11-05, PC: esp32dev-gateway in the matrix; `PARAM ERR refused_add count= last=` printed at boot by
        every mode (ParamRegistry::refusedAdds, test_param_registry +2 asserts); the NUL byte; the replay's two
        comments; CLAUDE.md's mode list and suite sentence, the status table's test and echo rows plus a gateway
        row, the guide's duplicate paragraph and node.radio_log. Host-checked by syntax and format only (no
        PlatformIO in the container); CI run 415 on the push: 11 ESP envs, host suites, format, all green. Gate closed.
   23.1 The OTA-and-emission edges: Whispernet closes its emission in release() / resume() (H1), the echo room
        releases ring and clip before the pull and prints the largest block (M3), the Analyzer refuses OTA while a
        SEQ run is active (M6). PC, then one remote round trip per mode. Gate: a failed OTA during a whisper replay
        and during an echo replay leaves both boards answering (bench session cited); an Analyzer OTA refused
        mid-run.
        2026-11-05, PC: Whispernet::closeEmission (called before release(): Behavior told the emission finished, the
        playback window and the pending answer dropped); the echo room stops its replay the Node's way, frees ring and
        clip (CaptureRing::end) and prints `ECHO ota largest_block=` before the pull, allocateEchoBuffers() after a
        failed one; the Analyzer answers `OTA result=busy reason=seq_active` while a run is active or queued. PC part
        done (e20f4a6, CI run 420 green); the gate's board part (a failed OTA during a whisper and an echo replay)
        open for the bench.
        2026-11-07, bench (radio, E1 echo, E5 whisper, a failed pull fired at the board right after a replay line):
        the board answered, but its echo room was gone. After the failed pull the heap held no 77 KB block for ring
        and clip (largest block 43-47 KB) and no delay line for Whispernet: `ECHO ERR ring_or_clip_alloc_failed` /
        `whisper_alloc_failed`, the next replay `clip_missing` (E1) and `short_writes` climbing (E5), until a reboot.
        Fix: a board that cannot get them back restarts (EchoApp::handleOtaCommand). Re-run on the same two boards:
        three failed pulls each, each board restarted, answered STATUS and replayed again. A good update was never
        affected. The Analyzer's refused OTA mid-run is not run (no Analyzer on the air). Gate met for the echo and
        whisper half.
   23.2 The train unit out of Behavior (M1 with D6): the Node hands Behavior the single-train duration from
        output.hop_* (as it hands the base grid), trainsInVerdict counts in it, native-fieldsim reads the same
        value; the 2026-11-05 overnight values reconsidered against the corrected count. PC, then a two-board chord
        check. Gate: two answers 100 ms apart raise the level by 2 on the board; T2h byte-identical.
        2026-11-05, PC: ResonantBehavior::setHeardTrainMs (kept by resetState like the base grid), the Node sets it in
        syncBaseBin from output.hop_* plus HopGapContract's 50 ms room-tail margin (125 ms for the glide; `RB
        hop_check heard_train_ms=` prints it), native-fieldsim derives the same from RuntimeDefaults; trainsIn(d,
        unit) host-tested on the old 215 and the glide's 125 (test_behavior_level +2). A verdict without a unit
        counts one train: the echo modes set none, so a whisper phrase now raises the level by 1, not by up to 3 as
        the 215 ms constant made of a long phrase (owner to confirm, whisper.level_max was tuned with the old count).
        2026-11-09: the overnight values ran on 7d8c4dfa, which has this count (8c4cfd4 is in it), and the owner took
        them as the Node's defaults. The two-board chord check on site stays open.
   23.3 The echo chain's host harness on the boards' geometry (M5): native-echoreplay (or one env per mode) with
        the boards' FEATURE_HISTORY flags, the echo room's and Whispernet's config builders in a header the shell
        and the replay share, the synthetic set re-run. PC. Gate: the replay's verdicts over
        tools/bench/synthwhisper.py's set re-recorded on the boards' geometry and compared with a board's WHISPER
        STATUS counts on the same WAV at the desk.
        2026-11-05, PC: src/detection/EchoProfiles.h holds both chains as values with the shipped defaults and one
        builder each (ClapChainValues / makeClapChain, WhisperChainValues / makeWhisperChain); EchoApp's Gate and
        Whispernet's Values embed them (the echo.* / whisper.* params bind into the same fields), the replay and the
        suites build from them. native-echoreplay carries the echo board's history (64 x 1 ms x 1, DetectionRuntime
        out as on the board), native-whisperreplay Whispernet's (64 x 8 ms x 2); each prints its geometry and
        refuses the other plan by name. test_echo_detection pins the echo geometry, the whisper cases moved to
        test_whisper_detection (64 x 8 ms x 2, the timbre module in the chain, +1 rustling case), test_envelope_runtime
        on the whisper geometry recording the flatness per loud block as the shell does; all three green on the host
        (15 tests). The replay's defaults are now the boards' values (they were the synthetic set's: --level-db -16
        brings that set to them). Open: the synthetic set re-run (its source WAV is the owner's) and the desk
        comparison with a board's WHISPER STATUS.
   Gate: 23.0-23.2 before the next remote update of an echo board and before the overnight values become defaults;
   23.3 before Whispernet is tuned further.
   Handover 2026-11-05 (the session that did the PC parts ended here; the next one starts from this):
   - On main: 23.0 (a6b0fee), 23.1 (e20f4a6), 23.2 (8c4cfd4), 23.3 (b8e2051, formatted in 295dba7: its subject names
     the suite, the file was EchoProfiles.h). CI green on each push (runs 415, 420, 422, 425: 11 ESP envs, the host
     suites under PlatformIO's Unity, both replays, format).
   - Skipped in that session: it ran in a cloud container whose network refuses the PlatformIO registry, so no pio
     there. The host suites it touched were run with a hand-written Unity stand-in (the five Behavior suites, 45
     tests; test_echo_detection, test_whisper_detection, test_envelope_runtime, 15) and then for real by CI; the ESP
     builds only in CI; nothing flashed, no board touched, no bench session.
   - Open, the gates' board parts: 23.1 a failed OTA during a whisper replay and during an echo replay, both boards
     answering after (`ECHO ota largest_block=` printed before the pull; a bench session). 23.2 two answers 100 ms
     apart raise the level by 2 on a board (`RB hop_check heard_train_ms=125`); the owner's usual T2h replay run (the
     change is in Behavior only, so T2h should be byte-identical: confirm); the 2026-11-05 overnight values
     reconsidered against the corrected count before they become defaults. 23.3 the synthetic set re-run on
     native-whisperreplay (`--level-db -16`; the source WAV is the owner's, tools/bench/synthwhisper.py) and the
     comparison with a board's WHISPER STATUS on the same WAV at the desk.
   - Behaviour changes for the owner to confirm: a whisper phrase now raises the level by 1 (was up to 3 by its
     length; whisper.level_max was tuned with the old count); the replay's defaults are the boards' values, so the
     research/whispernet.md command lines of 2026-11-01 need `--level-db -16` to reproduce; the echo room frees its
     ring and clip around an OTA and takes them back after a failed one.
   - Housekeeping: the remote branch ccr-02463034-rz5la2 holds nothing main lacks; a cloud session cannot delete it
     (the git proxy answers 403), delete it on GitHub. The echo modes' spec chapter and the other deferred items are
     under "Review leftovers" with their triggers; M4 (AmpExperimental's contrast scale) waits for 20.5.

24. [DONE 2026-12-24, closed; what is left stays in OUT-006 and BEH-006] The sound layer: OUT-006's aesthetic layer and BEH-006's variation over time, detection unchanged. (issue #90)
   roadmap-output.md OUT-006, roadmap-behavior.md BEH-006, PAR-009 for the params they need; docs/research/polyphony.md.
   Before the field with all nodes, in the first week of December (owner 2026-11-06), as a layer that changes the
   sound and leaves the detection layer as it is (decisions/2026-11-06-sound-layer-before-the-performance.md).
   DET-014 and BEH-007 change detection: after the performance. PC, then the desk with the nodes at hand.
   24.1 The trill: pulses on the base pitch before the climb, a cricket-like start (output.hop_trill_pulses, up to
        12, 0 = the plain train; output.hop_trill_gap_ms). Landed 2026-11-16 (90d94e2, 6e56f53): the composer puts it
        in front of the climb and shortens it if a call would pass the output's 6 s span; the boot check and the
        heard-train length count it; the param ids are appended (stored params are keyed by position). Owner
        2026-11-17: the trill is part of the performance (decisions/2026-11-17-trill-is-part-of-the-performance.md).
        Open: what it does to hearing (the matrix below); its values (pulses, gap, debounce, the click) settled
        before the freeze, and how they reach the boards (a changed default or PARAM SAVE). More substeps expected (24.1.x).
        Owner 2026-11-17: the trill keeps its release debounce, detection.scalar_release_debounce_ms 20 in the
        cricket preset (shipped 10): the call stays one sound across the 15 ms trill gaps.
        24.1.1 Broadband beside the climb (variant A), owner 2026-11-17: the call people can place
        (docs/research/broadband-localizable-call.md). Build: a high-passed click or short noise burst mixed into
        the tone at each step onset, above the highest window in use (about 6.5-8 kHz), a level param output.bb_level
        with 0 = today's output byte-identical; output layer only. Try: the level sweep (off, -20, -15, -10 dB) on
        contrast, shape.* and peak_bin, callmatrix.py against glide, then people pointing at a node.
        24.1.2 Broadband in the trill (variant B): the same source, but only in the trill pulses before the climb,
        so the matched climb carries none; one bin-wide pulse (the sine) is replaced or joined by the burst. Same
        param family, same measurements; the shape look-back (shape_pre_ms 120) is the point to watch.
        Built on the host 2026-11-17 as output.broadband_level (0..100 % of the tone's peak, 0 = off and the output
        unchanged), output.broadband_scope (0 every pulse = 24.1.1, 1 the trill's only = 24.1.2) and
        output.broadband_low_hz (default 6500): src/output/BroadbandBurst.h (high-passed noise click, 4 ms, the
        tone scaled by 1 / (1 + level) so the sum cannot clip), the request, the composer and I2sToneOutput; presets
        bb-all and bb-trill. Host suites pass (test_broadband_burst, composer, sound output); the I2S render itself is
        compiled and tried only on a board. Measured on the host: the click's 3.5 and 4.7 kHz bins lie about 20 dB
        under its 7 kHz bin. Open: the board try (level sweep, contrast, shape.*, callmatrix, people).
        Both are tried against each other and against cricket; the one that places better by ear and holds the
        matrix stays, or neither (variant C, broadband as the detection signal, is a detector change: after the
        performance).
   24.2 Presets as files: tools/bench/presets/*.preset (calm, cricket, deep, glide, low, lowwindow), applied by USB
        or radio with tools/bench/nodepreset.py (--capture writes a board's setup as a preset; glide is R1's field of
        2026-11-16), tools/bench/presetpage.py builds the page (since 2026-12-08 the cheatsheet's Presets tab, tools/bench/cheatsheet.py); the glide preset turns the trill off. A preset is
        params only: what it changes goes through PARAM SET, no new code path. pretryout_glide.preset is the reference
        setup, complete (50 params, 24 detection) and kept in the tree: applying it puts any board back, and a
        change to a default is made in the code and in pretryout_glide.preset in the same commit.
   24.3 Measure: tools/bench/callmatrix.py (3ab2dd4), the detection rate per call and window through the gateway,
        for the plain train, the trill and each preset in use. 2026-11-16, R1 and E2 playing, E3 a muted listener
        (bench/sessions/2026-11-16-call-matrix, -cricket-field, -low-window-field; 10 min a cell, one window each,
        the rate as the listener's valid detections over the other's calls): glide 77-89 % on all five windows
        (250-1250 .. 5500-6500 Hz); cricket 76-93 % on 1250-2250, 2500-3500 and 4000-5000 (2500-3500: glide 86-87,
        cricket 76-82), but 13-56 % on 250-1250 (E2 and E3 hear only the glide, ~121 / 86 ms: the low trill is not
        carried; R1 hears the whole call and rejects most, reason not printed) and 0-38 % on 5500-6500 (the room
        rings longer up there: the 375 ms call reads 432-446 ms against the 450 maximum, R1 logged none). So the
        trill as set holds only on the middle windows; a shorter trill for the high ones is the next try (a preset
        change). The analysis window of heard_by.py (0.4 s) is too short for the trill; callmatrix.py counts without
        one. E3's high, bursty floor (e3_selftest.md there) makes its column unusable until its supply or mic is
        checked (step 29).
        2026-11-18, R1 and E2 at about 1 m, 2500-3500 Hz, 10 min a call, both playing (bench/sessions/2026-11-18-
        bb-all-1m): bb-all 77-83 %, bb-trill 80-86 %, cricket 86-100 %, glide 92-95 %, no invalid verdict.
        The same night, one way (tools/bench/hearingtest.py: the listener muted, the player on a 2.5 s silence timer,
        5 min a block, both directions, two rounds reversed; bench/sessions/2026-11-18-hearingtest): 231-240 calls
        per call and direction, every one heard (98-100 %), except glide E2 to R1 228 / 238 (92-98 %), whose 10
        others R1 did detect: their inspect line came, the verdict line was lost on the radio. No invalid verdict,
        no detector reject, no call unheard. So the dip of the both-playing run was its counting (answer chains,
        overlapping calls), not the broadband click: at 1 m on 2500-3500 Hz all four calls are heard. E2 also logs a
        12 ms duration_too_short reject on R1's 300 Hz announce tone, every call. Open: the bb presets on the other
        windows and at room distance, and whether the click earns its place (localisation, 24.1.1).
   24.4 Further sound modifications, as they come (owner 2026-11-17: expected). Each one gets its own line here with
        its date and params, goes through the same matrix, and is cut or kept before the code freeze.
        24.4.1 A trill closer to a field cricket (owner 2026-11-19): each trill pulse fades in and out
        (output.trill_fade_ms), falls a little in pitch (output.trill_droop_hz), and the first pulses grow
        (output.trill_swell_pulses); every one 0 = off and the output unchanged. New preset fieldcricket; cricket
        stays as it is. Measured with hearingtest.py against cricket, on the bands where cricket holds.
        Built on the host 2026-11-19: src/output/TrillShape.h (pure, test_trill_shape), the request, the composer
        and I2sToneOutput; the climb is never shaped. fieldcricket sets fade 4 ms, fall 150 Hz, swell 3. Host suites
        pass, the four main images compile; the render itself is tried only on a board. Open: flash, listen, then
        the hearing test. R1 (USB) and E2 (radio) run this image since 2026-11-19 morning; cricket, bb-all, bb-trill
        and glide set the shape to 0, so applying one after fieldcricket turns it off.
   24.5 Trill-only with drift (owner 2026-11-19, decisions/2026-11-19-trill-only-drops-the-shape-check.md): the trill
        alone on the base bin, no climb, the shape check dropped by params; then behavior moves the base bin while
        its calls go unanswered, so the nodes settle on bins that work between them. Trill + glide stays the safe
        setup. Parts: (1) the decision; (2) presets trill and fieldtrill; (3) desk check at 1 m: heard against
        cricket (hearingtest.py) and false detections with no node playing, quiet and in the lab PC's noise file,
        against cricket, gate about one in ten minutes in noise. Run 2026-11-19 (R1, E2, 1 m, window 2500-3500; bench/sessions/2026-11-19-trill-desk): each node on its own bin (band_per_node 1) a one-bin call is heard
        only on a shared bin (trill 15-16 %, fieldtrill 9-20 %, cricket 99-100 %); every node on the whole window
        (band_per_node 0) trill 98-100 %, fieldtrill 99-100 %, cricket 98-100 %. False detections: 0 in 80 min
        per setup, quiet and noise, both presets; but the noise reached the onset only 1-4 s per 20 min, so the
        noise half is open: a louder rerun (falsealarm.py --conditions noise). Louder rerun 2026-11-19 evening (whole
        window, noise over the onset half the time): trill 4.5-5.2 false detections per 10 min, cricket 0 in 40 min;
        the gate fails. Owner 2026-11-19 evening (decisions/2026-11-19-trill-only-judged-at-the-tryout.md): trill-only
        is judged at the tryout on the whole window, preset trillrise (trill + 4-bin rise, shape check kept) is the
        backup, desk-checked the same night. Part 4 becomes a pitch map (hearingtest.py --listen band --pitches, trill,
        50 Hz steps 2500-3700) at 1 m (night of 2026-11-19) and 2 m (nodes moved 2026-11-20 noon, SELFTEST on every node after
        the move, run that night),
        E4 a third node if it is ready; parts 5-6 (drift) only if a pitch fails for a pair; (4) a map of the bins that fail per pair at room
        distance (hearingtest.py --bins); (5) the drift in behavior: N unanswered calls move the base one bin, a
        random direction turning at the band's edges, held once answered, away from a neighbour on the same bin,
        all params 0 = off, an RB seek log line; (6) a desk try at room distance from a failing bin, then three
        nodes. Judged in the room in step 18 against trill + glide.
        Run 2026-11-20 .. 11-23, three nights on the line R1 - E2 - E4 - E3, 1 m apart (1, 2 and 3 m at once; each
        node plays while the others listen; hearingtest.py --listen band --pitches; R1, the prototype, read apart):
        bench/sessions/2026-11-20-line-map-trill-taper (five presets, 15-25 pitches, loud noise),
        2026-11-21-line-map-trill-taper (glide and grain split: grain at 15 % nearly free, the glide costs 10-15 points
        at 2 m), 2026-11-22-line-map-trill-taper (the fallback). Between E nodes trill-taper 95-98 % at 1 m, 90-96 % at
        2 m, 16 false calls in 20 min of loud noise; trill-taper-rise 96-99 % / 93-99 %, 0 false calls on two nights.
        Owner 2026-11-23 (decisions/2026-11-23-trill-taper-rise-is-the-fallback.md): trill-taper-rise is the safe
        fallback; trill-taper, -glide and -glide-grain15 run in the room before narrowing. Owner's ear 2026-11-20:
        "rise nice, risefall very nice". For part 4: single pitches fail for single pairs at 2 m (trill-taper E2->E3 6 %
        at 3050-3150 Hz and 13-44 % at 2500-2600, the other direction 62-100 % there; on 2026-11-21 E2->E3 93 % over the
        15 pitches): by the rule above that brings the drift back; whether the holes are the room is untested (the
        nodes were not moved), so parts 5-6 are not started.
   24.6 Naming pass (owner 2026-11-19), the last substep before the freeze: the presets (glide, cricket,
        fieldcricket, bb-all, bb-trill, ...), the sound params (output.hop_trill_*, output.broadband_*, output.trill_*)
        and the scripts (callmatrix.py, hearingtest.py, nodepreset.py) read as one vocabulary; renamed together, the
        guide's pointers and the preset files in the same commit, and a stored param under an old path checked on
        every board.
   The rehearsal (step 25) runs with the trill on.
   Gate: on the desk every node hears the others as before (hop10 10 / 10 per base bin, nodecheck green on every
   board), T2h byte-identical, with the glide setup; then the code freeze until the performance. Detection CODE is
   unchanged; a detection PARAM may change when a sound setting needs it (owner 2026-11-17, decisions/2026-11-17-
   sound-layer-may-set-detection-params.md): the preset lists it, and the 24.3 matrix shows hearing no worse than
   glide in the same window, or the setting stays out of the performance.
   Gate result 2026-12-24: the trill ran as the tryout's call. The naming pass (24.6) and the drift by unanswered calls (24.5, parts 5-6) were
   not done.

25. [DONE 2026-12-24, closed: public on 2026-12-12 and 12-13] The tryout: public on 2026-12-12 and 12-13, 11-17 h, in the room from Thu 2026-12-10. (issue #91) On site.
   The field (18; BEH-008, BEH-009) is the tryout; no echo demo (20 deferred, owner 2026-12-07). A rehearsal of the whole evening with every board on its final image and its params saved
   (PARAM load stored= read at boot); the spares at hand.
   Gate: the rehearsal ran through in the room; the tryout on 2026-12-12 and 12-13.
   Gate result 2026-12-24: the owner's word on both days (issue #104, docs/lab/2026-12-21-tryout.md, "Visitors").

26. [DEFERRED 2026-12-07 with 20 (issue #102); the test recording passed 2026-11-13, the voices open] Whisper corpus: long recordings of several voices on the board's own mic. (issue #92) At the lab PC.
   ECHO-005 items 1-2. The firmware is built (REC, LongRecorder, tools/bench/longrec.py; compiled and host-tested
   2026-11-06, never run on a board), so the first thing on the bench is one board on USB and one test recording:
   frames complete, no dropped buffers, the baud back after. Then the sections for each voice (the list in
   ECHO-005), the noises, the room alone; a reference mic beside it if an audio interface is at hand. Owner and
   voices needed; I (Claude) prepare the plan, the cues and the labelling.
   Gate: a test recording with under 1 % of the samples missing; at least four voices, each with the same sections,
   and the room's noises, in a bench session cited.
   2026-11-13: the test recording on R1 (stripboard, the Whispernet image, 60 s): 100 % of the samples, no dropped
   buffers, the console back at 115200 (bench/sessions/2026-11-13-r1-rec-test). On the way: the recorder's ring
   takes the largest of 12 / 8 / 6 / 4 KB that fits (Whispernet's heap had no 12 KB block) and fills from the first
   frame; longrec.py --boot-wait / --setup / --status for a board that restarts when its port opens. Open: the
   voices and the noises (owner and voices).
   2026-11-16: the session tool, tools/bench/whispersession.py: one take at a time, each started by the operator's
   go after briefing the voice for that take (owner: no list of cues up front); 16 takes per voice (7.3 min of
   recording), --plan room for the noises once per day; WAVs and labels.csv in bench/sessions/<date>-whisper-corpus.
   Tried without a board (--dry-run). longrec.py split into functions it shares.

27. [DEFERRED 2026-12-07 with 20 (issue #102)] Whisper evaluation: the detectors compared, a classifier tried, held out by voice. (issue #93) PC.
   ECHO-005 items 3-4. The chain with the room-following onset, WebRTC VAD and Silero on the corpus; a small tree
   or logistic regression trained on some voices and judged on the others; the level window and the timbre checks
   re-tuned only if the corpus says where (a tuning pass of its own, logged). Feeds 20.6 (by 2026-11-27): does
   Whispernet trigger on whispers and stay quiet for the room's noises on the board's mic.
   Gate: the held-out table in docs/research/whispernet.md; a decisions/ file for the classifier (landed as a
   module with params, or dropped); 20.6 can name its mode.

28. [DONE 2026-12-24, closed; the 5 V rail at the light's cap goes to step 39] The light: a dimmed ring on the Aux port, under a hard current cap. (issue #94) PC, then the owner's bench.
   roadmap-output.md OUT-007; decisions/2026-10-13-light-half-amp-on-board-5v.md. Its own step before the code
   freeze (owner 2026-11-11), so the room from 2026-12-07 and the video run with the light ("Licht ist Pflicht",
   Case V1). V1 most likely a PWM-dimmed ring on Aux S2 (GPIO 18) of the stripboard (owner 2026-11-11: "probably").
   28.1 With the owner: the ring and what the light shows (states, colours). Owner 2026-11-11: a WS2812 ring or a
        MOSFET-switched PWM one, chosen by about 2026-11-18; the kind a board-config constant, never a param
        (OUT-007). The shared part and the PWM driver first, the WS2812 driver only if that ring is chosen.
        Owner 2026-11-13: a WS2812 RGB strip of 28 pixels (14 since 2026-11-18); HSB with B the level; per state colour A (idle, rising
        to ~0.5 toward the call) and B (heard, emitting to 1.0, afterglow), the frequency setting both hues, two
        variants each for the idle and the heard hue; echo a steady glow, Whispernet the smoothed replay
        (decisions/2026-11-13-light-colour-model-and-states.md). The PWM driver is no longer needed.
   28.2 PC: LightOutput, the cap (build-time ceiling, a param below it) and the state mapping, host-tested; the
        pin on the stripboard's board config (the lochraster_v1 board; Aux pins reserved there).
        2026-11-13 (0b54c9c0): PixelStrip (WS2812 / SK6812 on RMT), the 0.5 A cap at build time and the LIGHT test
        command. Owner 2026-11-13: the cap and a perceived curve at the driver, one level 0..1 above it
        (decisions/2026-11-13-light-level-scalar-cap-in-hal.md); built the same day (src/hal/LightCurve.h,
        PixelStrip::showLevel, LIGHT <0..100> on that scale, test_light_curve). Built 2026-11-13 after the colour
        decision: HSB in the driver (one scale, white at the cap; frames sent without blocking the loop), NodeLight
        (the Node's states, both idle and both hue variants), EchoLight (echo glow, Whispernet's replay), light.*
        params with light.max_ma below the cap, LIGHT hsb / auto; test_node_light; the param registry holds 80 (the
        Node 70). On R1 the same evening (e9212ad9): no dropped audio in 4 min of a busy field, longest block
        3.6 ms, SELFTEST 3/3 PASS at 40-42 dB with the others muted
        (bench/sessions/2026-11-13-r1-light-effects). Open: the hues and timings set by eye.
        Owner 2026-11-15 on R1: too much colour change. Rebuilt the same day: one colour per node from its own
        base, a floor (never off), the jump on the chirp and not the announcement, a 2 s afterglow, dither across
        the pixels; the estimate at 13 mA a channel (the 2026-11-13 measurement), the build cap 0.8 A with
        light.max_ma at 0.5 A until 28.3's rail check at 0.8 A (decisions/2026-11-15-node-light-one-colour-and-
        floor.md, 2026-10-13-light-half-amp-on-board-5v.md revised). On R1 (USB) the same evening.
   28.3 Bench, on the HW-001 prototype or a breadboard node with the ring: the ring at its cap measured; the 5 V rail
        with the light at its cap, the hop train at the shipped level and the radio, in the closed case; the mic's
        floor in the band with the light off and at its cap. A measurement, not a tuning pass.
        2026-11-13, R1 (stripboard board 1, a 30-pixel WS2812 test strip, not yet the ring, no case): the light at
        its cap against audio and radio, no effect beyond about 2.5 dB of the amp check's SNR with the radio on
        (82 SELFTESTs PASS, no dropped audio, no failed sends); current at 24 V only: off 0.034 A, cap 0.109 A,
        the strip ~0.31 A at 5 V against the firmware's 500 mA estimate; 3.3 V data drove it without flicker at the
        bench wiring (owner, by eye). Open: the 5 V rail itself, the ring,
        the closed case, the white reel's type (issue #94 check 3; the strip chosen is the black RGB reel, owner
        2026-11-13). bench/sessions/2026-11-13-r1-light-power,
        -r1-light-radio-stress, -hw005-radio-vs-mic.
   Gate: OUT-007's gate; the light on every board checked in 21.4 before 2026-12-07.
   Gate result 2026-12-24: the light ran on all twelve; the 5 V rail at its cap in the closed case was not measured.

29. [DONE 2026-12-24, closed unfinished: the rebase in a quiet room is a line of step 35] The floors: do the nodes measure the same room alike, and one rebase for all. (issue #100) On the bench, then in the room.
   roadmap-node.md NODE-020. Owner 2026-11-17: observation first.
   29.1 Observe: audio.baseline and the baseline state of every board (NET * RB STATUS), at a few moments of a
        day and after a boot; PARAM load stored= read first. Boards or moments? A lab note in docs/lab/.
        2026-11-16 19:20-19:30, every board muted (bench/sessions/2026-11-16-call-matrix/e3_selftest.md): quiet
        audio.level R1 2-62, E2 10-82, E3 106-200; SELFTEST mic floor_mean / peak E2 706 / 16274, E3 1429-1547 /
        27-28k; a quiet-gated RB rebase found 1 s of quiet on E2 in 3 s, on E3 not in 20 s (bursts above the gate
        of 400), then passed twice; E3's boot after an OTA ended in FAILED_NO_QUIET and ran without a baseline
        until the rebase. E3 also reboots within 10-35 s whenever it may play (output.silent 1 saved since). Board,
        not room; its supply or mic to be checked by the owner. 2026-11-18, owner: E3 carries an electrolytic
        capacitor from the BOOT pin to GND or VIN (which one not yet known; whether E2 has one too, unchecked); a
        first suspect for the reboots and the noise, to be traced on the board.
   29.2 The installation's procedure: NET * RB rebase force while the room is quiet (RB rebase when the gate
        should decide); confirm the radio path takes the forced route; a line in notes_manual.md.
        2026-11-17 (code reading, no board): the radio path is the serial path. RemoteCommandPolicy lets every
        "RB ..." through, runRemoteCommand hands the text to handleSerialLine, the same kCommands table, so
        "RB rebase force" reaches handleRebaseForceCommand; commands go out 3 times and receivers drop repeats by
        seq. A node in SELFTEST refuses (RB rebase refused busy=selftest). A forced rebase also resets Behavior,
        detection state and the counters, so it is not a pure floor reading. Open: on the boards.
   Gate: the baseline spread measured and dated (bench/sessions/... cited), the procedure written and tried on
   the boards in 21; no threshold changed.
   Gate result 2026-12-24: not met: no dated baseline spread, the procedure not tried on the boards. The nodes' floors per pitch in the room lay
   within a few dB of each other (bench/sessions/2026-12-20-room-baseline).

30. [DONE 2026-12-24, closed except the tag, which step 32 carries] The tryout's minimum: one image, one stored call, the switch by radio. (issue #102)
   Owner 2026-12-07. No code freeze: new code is tried in the room, with a marked fallback to return to (30.4).
   30.1 One image for all nodes: the breadboard nodes rewired to the RC2 pinout, every node on `esp32dev-lr2`; the
        six RC2 boards (soldered 2026-11-25) in src/app/NodeRoster.h with their MACs and a base bin each; the roster
        comments of the rewired breadboard nodes say lochraster_v2 (the roster keeps no board type, only the comment).
        2026-12-07 (PC): the paths that could still put a D-AMP image on an lr2 board: tools/bench/otaserve.py served
        `esp32dev` as node.bin by default and printed `NET * OTA` for it (every board at once), now lr2 and the
        gateway only unless --allow-any-board; qualify.py flashed `esp32dev`, now `--env esp32dev-lr2` by default;
        platformio.ini's default env (a bare `pio run -t upload`, the IDE's upload button) is now esp32dev-lr2.
        2026-12-07 (board, USB): R2 to R7, the six RC2 boards, in the roster, on esp32dev-lr2, trill-taper-rise
        stored (stored=5). Check C (audio): none met the target (SNR 30 dB), all six accepted as they are by the owner;
        one dead mic swapped out; R3, R5 and R7 the weakest (docs/lab/2026-12-07-rc2-batch-boards.md). The param
        registry was full at 80, now 96. LED, power and OTA are a separate test round (owner). Open: check D (radio);
        the roster's base bin has no effect on the default 5-step train (every board boots rotation=0).
        Not blocked: an explicit `pio run -e esp32dev -t upload`, and the firmware, which checks no board type at
        boot or before an OTA (#85's board guard was never built). Open: which breadboard nodes are rewired (owner to name them).
        2026-12-08 (board): E0 by OTA and R2 by USB on e7728e58 (LIGHT by radio); NET R2 LIGHT alt answered ok,
        14 pixels, 182 mA estimated. R2's image of 2026-12-07 answered OTA with no_credentials: built without
        include/wifi_secrets.h, so R3-R7, flashed the same day, likely need one USB flash too before OTA reaches them.
        2026-12-08: the twelve LED strips checked one by one on R2 (LIGHT alt by radio); R2 on 12 V: 68 mA dark, 156 mA
        alt, 256 mA full white. The nodes run on 12 V (decisions/2026-12-08-nodes-on-12-v.md).
        2026-12-08, in their cases: R3-R7 USB-flashed (e241894d, the code of e7728e58, OTA credentials in), R2 already
        on it; nodecheck_one 23 / 23 on each (R7's first SELFTEST failed amp unstable on USB power alone, steady on
        12 V), the light sequence by radio ok on each, trill-taper-rise kept (stored=5). bench/sessions/2026-12-08-
        nodecheck-one-r2 .. -r7. SELFTEST external skipped throughout (one board on at a time). Lesson: the amp check
        needs the 12 V on, not USB alone.
        2026-12-08, seven in a layout on one 12 V string (R1 at the end, R2/R3, R4/R5, R6/R7 left and right, 1.5 m
        or less; supply limit 3 A): the loop watchdog (4adbcf13, src/app/LoopWatchdog.h) checked on R7 by OTA with
        the OTA_TEST_HANG image: back on its previous image 17 s into a boot at about 20 s after the hang image's
        start (the watchdog; the OTA deadline would have been 60 s). Then NET * OTA: all seven on 4adbcf13, confirmed.
        R1 (on dd22ab0a, stored=1 stale=1) reset, trill-taper-rise applied and saved: every node PARAM load stored=5
        applied=5 stale=0 invalid=0.
        2026-12-10 (board): R8 to R12, the second batch, in the roster and on rc2 (058de11a, tag 2612_tryout-rc2) by
        USB, R1 to R7 by OTA; tryout_chirp_rc1 with chain length 100 stored on all twelve. Setup faults and the
        checks for the room: docs/lab/2026-12-10-second-batch-r8-r12.md.
   30.2 trill-taper-rise stored on every board by PARAM SAVE (survives every reflash); the check per board is
        `NET * PARAM LOAD` (stored=N, the same N everywhere, stale=0 invalid=0). The lines: notes_manual.md, "The
        tryout setup". 2026-12-08 evening, owner: the rise-less trill-taper-glide-grain15 is the stored call,
        trill-taper-rise the safety fallback (decisions/2026-12-08-grain15-stored-rise-fallback.md); all seven
        saved with hue_high 200 and BEH-010's 50 Hz positions (bench/sessions/2026-12-08-field-observe).
   30.3 Switching in the room, Thu / Fri: trill-taper-glide-grain15 and trill-taper-glide-risefall by
        nodepreset.py through the gateway, back with `NET * PARAM LOAD` (the same section); since grain15 is
        stored, the fallback is the trill-taper-rise preset sent live. 2026-12-08 evening: ten reseeds with the stored
        state, one cluster within 150 Hz in 8 of 9 finished rounds, at a different place each time (2650-3300 Hz), 1-14 min
        to settle (bench/sessions/2026-12-08-field-observe); then chain length 50 live and the room's state captured as the
        preset tryout_chirp_rc1. The radio path is the
        one hearingtest.py used on the line nights (2026-11-20 .. 11-22, four nodes); not yet run on all nodes.
        The second call is the one with the trill, the taper and the rise but no grain (owner 2026-12-07; #102 named
        it trill-taper-risefall, which no preset is): trill-taper-glide-risefall, not run on the line nights.
   30.4 The safe fallback, marked: once every node is on its checked image at the setup (nodecheck green), the
        commit is tagged `fallback-tryout` and its esp32dev-lr2 build kept as fallback.bin on the lab PC (not
        rebuilt; it holds the WiFi password, so outside the repo). Going back is two lines, no build: otaserve.py
        --dir <that folder>, then `NET * OTA url=.../fallback.bin token=<t>` and `NET * PARAM LOAD`. A new image that
        crashes or hangs in its first 60 s falls back by itself (src/app/FirmwareOta.h). New code keeps its new
        params at 0 = unchanged, so the stored call sounds the same on it; a stored path the fallback lacks shows as
        stale= at its boot and does no harm. A new fallback only by the owner's word: move the tag, replace the bin.
   Gate: every node in the roster on esp32dev-lr2, `PARAM load stored=` the same on every board, both switches and
   the way back heard in the room; then 18 and 25.
   Gate result 2026-12-24: one image and one stored state on all twelve, switched by radio (bench/sessions/2026-12-19-as-left/asleft.md). The
   `fallback-tryout` tag was never made; the final state's tag is open (issue #104).

### The phase's goal, as it stood

Proposed at the cut-over, for the owner to confirm (2026-10-29): from an installation-ready node to a network that
behaves as a field in its room. The node is done as a device (milestone "installation-ready node",
decisions/2026-10-26-milestone-installation-ready-node.md: soak, band, review fixes, OTA firmware). This phase is
about what the nodes do together and where: answers that follow the field level (BEH-008, decided 2026-10-29), the
network measured in the tryout room (5 x 6 m, 1 m spacing; who hears whom, reach and margin), and the bench kept
honest by a standing sanity check.

Owner 2026-11-06: the phase ends with the performance on 2026-12-13 in the tryout room, which is the performance
room. The field of nodes is the performance; Whispernet and the echo room are a demo (which one first: 20.6, by
2026-11-27). The room is open before 2026-12-07 for measuring and preparing with a few nodes; from 2026-12-07 with
all of them, ten on stripboard, breadboard nodes as the fallback
(decisions/2026-11-06-ten-stripboard-nodes-breadboard-fallback.md). In the first week of December a sound layer
that leaves detection as it is (24; decisions/2026-11-06-sound-layer-before-the-performance.md), then the code is
frozen: params and fixes for real faults only.

Owner 2026-12-07 (issue #102, a reduced plan after illness): the tryout is public on Sat and Sun 2026-12-12 and
12-13, 11-17 h; the move into the room is Thu 2026-12-10. The minimum is step 30: one `esp32dev-lr2` image on every
node, trill-taper-rise stored on every board, two other calls switched by radio in the room. Dropped for the tryout:
the echo room and Whispernet (20, with the whisper steps 26 and 27 that feed its demo), the rest of the sound layer
(24), the floors (29). No code freeze (owner 2026-12-07, later: "the point of the tryout is trying things"): new code
may go onto the boards in the room, as long as a marked safe fallback is one OTA away (30.4). The plan below is the one
of 2026-11-06, kept for the dropped steps' dates.

```text
until 11-30     23's board parts; 20.5 with PAR-018; the echo modes on the desk; 21, every board over the bench;
                28 the light
November        13.1 and 15 in the room with a few nodes; the room's noise for 20.4
by 11-27        20.6 the demo's mode first
12-01 .. 12-06  24 the sound layer; then the code freeze
12-07 .. 12-12  18 the field with all nodes; 20.4 the demo set up; 25 the rehearsal
12-13           25 the performance
```

### The status log, as it stood

Status update 2026-12-24: the tryout is over; its analysis is in docs/lab/2026-12-21-tryout.md. The next phase is a
draft for the owner, docs/research/next-phase-2026-12-24.md; until it is decided, no step below is closed or reordered.
Status update 2026-12-07: the owner's reduced plan after illness (issue #102): the tryout public on 2026-12-12 and
12-13, 11-17 h, the move into the room on 2026-12-10; step 30 the minimum (one lr2 image, trill-taper-rise stored,
the switch by radio), later the same day no code freeze but a marked fallback (30.4); 20, 26, 27, 29 and the rest of 24 deferred to after it. The tool paths
that could put a D-AMP image on an lr2 node are closed (30.1); the roster's six RC2 MACs open.

Status update 2026-11-11, later: the stripboard's board config (BOARD_LOCHRASTER_V1, esp32dev-lr1*, a pin check at
compile time; decisions/2026-11-11-stripboard-board-variant.md) for HW-001, compiled by CI, not yet on a board.
Status update 2026-11-11: step 28 added (the light, OUT-007, issue #94; owner: its own step before the freeze, by
2026-11-30); the 0.5 A cap from 2026-10-13 filed as a decision.
Status update 2026-11-06, later: steps 26 (whisper corpus, issue #92) and 27 (whisper evaluation, issue #93) added with
ECHO-005 (owner): the long-recording firmware is built (REC over USB), the first host findings are in whispernet.md.
Status update 2026-11-06: the plan to the performance on 2026-12-13, set with the owner: the tryout room is the
performance room, open before 2026-12-07 for a few nodes and from then for all; ten nodes on stripboard, breadboard
as the fallback (21.4, 2026-11-30); 20.5 with PAR-018, 20.6 the demo's mode by 2026-11-27, 20.4 in two parts; new 24
the sound layer (#90), 18 the field with all nodes (#80 retitled), new 25 the performance (#91); "Carried over"
became "After the performance", tentative blocks A to I. Finished steps fold to a Result line (the phase archive).
Status update 2026-11-05, late: step 23's PC parts (23.0-23.3) on main, CI green; the board parts and the
synthetic-set re-run open (the handover under step 23). 20 running, 20.5 before 20.4.
Status update 2026-11-05, evening: the review (docs/research/architecture-and-code-review-2026-11-05.md) cut into
step 23 (#89, next on the PC: CI, the OTA edges, the train unit, the echo host harness) and leftovers with
triggers; 20 running, 20.5 before 20.4.
Status update 2026-10-31: 17 done (8-bin band, base bins, glide; desk and soak), 14.2 closed, 16.3 run (one
mark, time to quiet, for the owner); 19 next.
Status update 2026-10-30, late night: the owner set 17 (wider band) and 19 (range) due 2026-12-06, 17 pulled
forward; 20 (echo, whisper) nice to have, parked after 20.1's PC part (the shell esp32dev-echo). 14.2's board check
done on a5193220, its short soak running; next on the bench 16.3.
Status update 2026-10-30, night: the owner set 20 ahead of 17 and 19 (both echo modes by 2026-12-13); 20.1's PC
part starts while the soak holds the boards. (Reversed later that night, above.)
Status update 2026-10-30, latest: step 21 added (the installation's nodes: a stripboard prototype, ten boards, ten
cases; roadmap-hardware.md; issue #85), beside 20 on the owner's hours.
Status update 2026-10-30, later: step 20 gets the date 2026-12-13 for both modes and a plan (roadmap-echo.md); its
substeps carry the weeks and decision points.
Status update 2026-10-30, late: step 20 added (the echo room and Whispernet in the tryout room, one OTA each; issue
#84, roadmap-echo.md); place after 18 to be set by the owner.

Status update 2026-10-30: 14 done (14.0 max duration 450, 14.1 review fixes b006c00); 13 running (13.2-13.4 done,
13.1 and the other distances on site); the 47 h soak on b006c00 (stopped early, see 14.2)
(bench/sessions/2026-10-29-step14-soak47, soakcycle --steps margin --chord --noise-play: margin, chords and music
every hour). New items DET-019, ANA-010, PAR-018 (carried over); platform decided off Arduino, not scheduled.
Status update 2026-10-29, late: 12.4 done (5f1aa75, readability pass archived); 13 next (13.1 on site Sunday).
Status update 2026-10-29, night: 12.4 the readability pass (owner), before 13; the other session's 12.5 folded in.
Status update 2026-10-29, evening: 12 done (review 1 high / 9 medium / ~25 low fixed and checked on the boards, sanity
check green, quiet gate 20 s, docs statuses current). Next: 13, the margin, remote.
Status update 2026-10-29, later: order 12-19 set with the owner (whole numbers, dot substeps; check, understand,
build, room); remote-only bench until 11-01, then 11-03. Next: 12.0, the code review.
Status update 2026-10-29: phase opened at the cut-over (the previous file archived).
