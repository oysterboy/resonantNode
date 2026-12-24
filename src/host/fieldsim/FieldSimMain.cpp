// native-fieldsim (BEH-008): N real ResonantBehaviors (the firmware's, not a model) through a fake room.
//
// Each node ticks at 1 ms. When its Behavior asks for a chirp the node sounds for the train's span (an idle call:
// its announcement, a gap, then the train); every node that hears it (the hearing matrix) gets a verdict after the
// train ends, unless it was sounding or inside its own-emit suppression while the train played. Several trains
// heard by one node are merged by the detector's rule (bench/sessions/2026-10-29-step14-rotations): starts less than
// 230 ms apart are one occurrence, counted by its duration (ResonantBehavior::trainsInVerdict); 230 ms or more apart
// are separate verdicts. The verdict comes 20 ms after the occurrence ends (release debounce plus inspection).
//
// Reports the decision's gate (decisions/2026-10-29-answers-follow-the-field-level-automaton.md, BEH-008):
// chains end (3 s silence within 30 s in 80 % of starts), no minute over 100 emissions, chords under 25 % of rounds
// in a chain's first half and above in its last, the first answer to a call later than 1 s in most chains.
//
// --bands on|none (decisions/2026-10-31-bands-per-node.md): a band per node instead of the shared one. Each
// node's 5-bin window sits at one of 8 positions on 2200-4950 Hz (12 bins); its Behavior's base bin is the
// position (BehaviorGateConfig::bandPerNode, setBaseGrid with a 5-bin window). A listener hears a train when the
// acoustic matrix lets it and the windows are at most 2 bins apart (bench/sessions/2026-10-31-step19-hearing-radius);
// it sees the part inside its window, lowest and highest bin, as the firmware's bin track does (the bank's peak
// never lands on a guard bin). on: the firmware's wander (a random position before an idle call when nothing was
// heard since the last one); none: the windows only glide and scatter.
//
//   program --matrix all|line|line2 --nodes 5 --hours 4 --seed 1 [--offset 0|1] [--jitter MS] [--levels L] [--old]
//           [--no-glide] [--bands on|none] [--range-low HZ] [--scatter BINS] [--emissions out.csv]
//
// A measured or assumed room (BEH-014, a call that travels): --hear FILE replaces the matrix with a chance per pair, N
// lines of N percentages, line = listener, column = speaker. --preset FILE takes the behavior.* lines of a
// tools/bench/presets file, --set NAME=VALUE one of them (the names without "behavior."). --train-ms MS is a longer
// call, --max-duration MS drops an occurrence longer than that as the detector does: two overlapping long calls are
// then not heard at all. --kick S lets only node 0 call, every S seconds, with every idle call off. With --train-ms an
// idle call has no announcement (the light announces it). tools/sim/travel.py drives these.
//
// Not in the firmware, tried here first: --repeat N --repeat-after MS, a node that hears no call within MS after its
// own ended calls again, up to N times (it goes out as a test chirp, which a rest does not hold back). --spells PCT:MS
// makes each listener deaf for that share of the time in spells of about MS, for losses that come in a row.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "../../app/RuntimeDefaults.h"
#include "../../behavior/ResonantBehavior.h"
#include "../../detection/HopGapContract.h"

namespace {

// The hop train as shipped (output.hop_* defaults: 15 ms x 5, gap 0 = the 75 ms glide).
constexpr unsigned long kShippedTrainMs = runtime::kDefaultHopSteps * runtime::kDefaultHopPulseMs +
    (runtime::kDefaultHopSteps - 1) * runtime::kDefaultHopGapMs;
unsigned long gTrainMs = kShippedTrainMs;
unsigned long gLeadInMs = 500 + 200;  // output.idle_announce_ms and the gap before the train (approximate)
constexpr unsigned long kTailMs = detection::kHopRoomTailMarginMs;  // a train reads this much longer as a verdict
constexpr unsigned long kVerdictLagMs = 20;    // release debounce + inspection
constexpr unsigned long kMergeMs = 230;        // starts closer than this merge into one occurrence

uint64_t gRng = 88172645463325252ULL;
uint32_t simRandom(uint32_t bound) {
    gRng ^= gRng << 13;
    gRng ^= gRng >> 7;
    gRng ^= gRng << 17;
    return bound == 0 ? 0U : static_cast<uint32_t>(gRng % bound);
}

// The 8-bin band with a 5-step train (BEH-009): bases 0..3 at 2950 + 250 * base. With --bands: 8 window positions
// from 2200 Hz.
uint32_t gBandLowHz = 2950;
constexpr uint32_t kBinHz = 250;
uint32_t gBases = 4;
constexpr int kBandRadiusBins = 2;
constexpr int kTrainBins = 5;

struct Emission {
    unsigned long startMs;     // the train's start (an idle call's train starts after its announcement)
    int node;
    bool idle;
    uint32_t base;  // the base bin the train started on
};

struct Occurrence {  // one listener's open occurrence: merged trains
    bool open = false;
    unsigned long startMs = 0;
    unsigned long endMs = 0;
    int lowestBase = 0;   // a chord's lowest bin seen, as a base index on the grid
    int highestBase = 0;  // its highest bin seen (a band per node reads a sender below from it)
};

struct HeardTrain {
    unsigned long startMs;
    unsigned long endMs;
    int lowest;   // the lowest bin the listener sees, as an index on the grid
    int highest;  // the highest
};

struct Node {
    ResonantBehavior behavior;
    unsigned long soundingUntil = 0;  // the node's own output (announcement + train)
    bool sounding = false;
    Occurrence occ;
    std::vector<HeardTrain> heardTrains;  // pending merge per listener
    unsigned long ownEndMs = 0;           // --repeat: the last own call's end
    unsigned long repeatAtMs = 0;         // when to call again if nothing was heard; 0 = not waiting
    int repeatsLeft = 0;
    unsigned long deafFromMs = 0;  // --spells: the next or running deaf spell
    unsigned long deafToMs = 0;
};

bool heard(const std::string& matrix, int listener, int speaker) {
    if (listener == speaker) {
        return false;
    }
    const int d = abs(listener - speaker);
    if (matrix == "all") {
        return true;
    }
    if (matrix == "line") {
        return d == 1;
    }
    if (matrix == "line2") {
        return d <= 2;
    }
    return false;
}

// The behavior.* params the simulation can take, by their registry names (src/app/ParamBindings.h).
bool setBehavior(BehaviorGateConfig& c, const std::string& name, uint32_t v) {
    struct Entry {
        const char* name;
        uint32_t BehaviorGateConfig::*field;
    };
    static const Entry kEntries[] = {
        {"wait_after_heard_ms", &BehaviorGateConfig::waitAfterHeardMs},
        {"after_own_no_answer_ms", &BehaviorGateConfig::refractoryAfterEmitMs},
        {"after_own_deaf_ms", &BehaviorGateConfig::behaviorSuppressSelfChirpMs},
        {"after_own_tail_ms", &BehaviorGateConfig::detectionSuppressTailMsOwnEmit},
        {"call_after_silence_ms", &BehaviorGateConfig::idleTimeoutMs},
        {"call_after_silence_spread_ms", &BehaviorGateConfig::idleTimeVariationMs},
        {"call_blocked_after_heard_ms", &BehaviorGateConfig::idleBlockedAfterHeardMs},
        {"call_blocked_after_own_ms", &BehaviorGateConfig::idleBlockedAfterOwnEmitMs},
        {"rest_ms", &BehaviorGateConfig::restMs},
        {"chain_length", &BehaviorGateConfig::levelMax},
        {"level_fall_ms", &BehaviorGateConfig::levelDecayMs},
        {"answer_spread_ms", &BehaviorGateConfig::answerJitterMs},
        {"start_chance_pct", &BehaviorGateConfig::startChancePct},
        {"plateau_pct", &BehaviorGateConfig::plateauPct},
        {"hold_off_pct", &BehaviorGateConfig::holdOffPct},
    };
    if (name == "spread_shrinks") {
        c.answerJitterShrinks = v != 0;
        return true;
    }
    for (const Entry& e : kEntries) {
        if (name == e.name) {
            c.*(e.field) = v;
            return true;
        }
    }
    return false;
}

// The behavior.* lines of a preset; the ones the simulation does not model (pitch, firefly) are left out.
bool loadPreset(BehaviorGateConfig& c, const char* path) {
    FILE* f = fopen(path, "r");
    if (f == nullptr) {
        return false;
    }
    char line[512], name[64];
    unsigned long v = 0;
    while (fgets(line, sizeof(line), f) != nullptr) {
        if (sscanf(line, "PARAM SET behavior.%63s %lu", name, &v) == 2) {
            setBehavior(c, name, static_cast<uint32_t>(v));
        }
    }
    fclose(f);
    return true;
}

bool loadHearing(std::vector<int>& pct, int n, const char* path) {
    FILE* f = fopen(path, "r");
    if (f == nullptr) {
        return false;
    }
    pct.assign(static_cast<size_t>(n) * static_cast<size_t>(n), 0);
    size_t got = 0;
    while (got < pct.size() && fscanf(f, "%d%*[ ,\n]", &pct[got]) == 1) {
        ++got;
    }
    fclose(f);
    return got == pct.size();
}

}  // namespace

int main(int argc, char** argv) {
    std::string matrix = "all";
    int n = 5;
    double hours = 4.0;
    unsigned long seed = 1;
    int offset = -1;
    bool old = false;
    long jitter = -1;
    long levelMax = -1;
    int shrink = -1;  // -1: the firmware's default
    bool glide = true;
    std::string bands;  // empty: the shared band
    long rangeLow = 2200;  // --bands: the range's low edge (its top stays 4950)
    long scatter = -1;  // the scatter's range in bins (0 = anywhere); -1: the firmware's default
    const char* emissionsPath = nullptr;
    const char* hearPath = nullptr;
    const char* presetPath = nullptr;
    std::vector<std::string> sets;
    long trainMs = -1;
    unsigned long maxDurationMs = 0;  // 0: no limit
    unsigned long kickMs = 0;
    int repeats = 0;
    unsigned long repeatAfterMs = 1200;
    unsigned long spellPct = 0, spellMs = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--matrix" && i + 1 < argc) {
            matrix = argv[++i];
        } else if (a == "--nodes" && i + 1 < argc) {
            n = atoi(argv[++i]);
        } else if (a == "--hours" && i + 1 < argc) {
            hours = atof(argv[++i]);
        } else if (a == "--seed" && i + 1 < argc) {
            seed = strtoul(argv[++i], nullptr, 10);
        } else if (a == "--offset" && i + 1 < argc) {
            offset = atoi(argv[++i]);
        } else if (a == "--jitter" && i + 1 < argc) {
            jitter = atol(argv[++i]);
        } else if (a == "--levels" && i + 1 < argc) {
            levelMax = atol(argv[++i]);
        } else if (a == "--shrink") {
            shrink = 1;
        } else if (a == "--no-shrink") {
            shrink = 0;
        } else if (a == "--bands" && i + 1 < argc) {
            bands = argv[++i];
        } else if (a == "--range-low" && i + 1 < argc) {
            rangeLow = atol(argv[++i]);
        } else if (a == "--scatter" && i + 1 < argc) {
            scatter = atol(argv[++i]);
        } else if (a == "--no-glide") {
            glide = false;
        } else if (a == "--old") {
            old = true;
        } else if (a == "--hear" && i + 1 < argc) {
            hearPath = argv[++i];
        } else if (a == "--preset" && i + 1 < argc) {
            presetPath = argv[++i];
        } else if (a == "--set" && i + 1 < argc) {
            sets.push_back(argv[++i]);
        } else if (a == "--train-ms" && i + 1 < argc) {
            trainMs = atol(argv[++i]);
        } else if (a == "--max-duration" && i + 1 < argc) {
            maxDurationMs = strtoul(argv[++i], nullptr, 10);
        } else if (a == "--repeat" && i + 1 < argc) {
            repeats = atoi(argv[++i]);
        } else if (a == "--repeat-after" && i + 1 < argc) {
            repeatAfterMs = strtoul(argv[++i], nullptr, 10);
        } else if (a == "--spells" && i + 1 < argc) {
            if (sscanf(argv[++i], "%lu:%lu", &spellPct, &spellMs) != 2 || spellPct == 0 || spellPct >= 100) {
                fprintf(stderr, "--spells takes PCT:MS, PCT 1..99\n");
                return 2;
            }
        } else if (a == "--kick" && i + 1 < argc) {
            kickMs = strtoul(argv[++i], nullptr, 10) * 1000UL;
        } else if (a == "--emissions" && i + 1 < argc) {
            emissionsPath = argv[++i];
        } else {
            fprintf(stderr,
                    "usage: %s --matrix all|line|line2 --nodes N --hours H --seed S [--offset 0|1] [--jitter MS] "
                    "[--levels L] [--no-glide] [--bands on|none] [--range-low HZ] [--scatter BINS] [--old] "
                    "[--emissions out.csv] [--hear FILE] [--preset FILE] [--set NAME=VALUE] [--train-ms MS] "
                    "[--max-duration MS] [--kick S] [--repeat N] [--repeat-after MS] [--spells PCT:MS]\n",
                    argv[0]);
            return 2;
        }
    }
    gRng ^= 0x9E3779B97F4A7C15ULL * (seed + 1);

    BehaviorGateConfig cfg;  // shipped: the level automaton
    if (offset >= 0) {  // otherwise the firmware's default
        cfg.levelOffset = static_cast<uint32_t>(offset);
    }
    if (jitter >= 0) {
        cfg.answerJitterMs = static_cast<uint32_t>(jitter);
    }
    if (levelMax >= 0) {
        cfg.levelMax = static_cast<uint32_t>(levelMax);
    }
    if (shrink >= 0) {
        cfg.answerJitterShrinks = shrink == 1;
    }
    cfg.baseGlide = glide;
    if (scatter >= 0) {
        cfg.baseScatterBins = static_cast<uint32_t>(scatter);
    }
    if (old) {  // --old: the fixed answer without the level automaton (the old rest triggers were retired 2026-11-06)
        cfg.levelMax = 0;
        cfg.restMs = 5000;
    }
    if (presetPath != nullptr && !loadPreset(cfg, presetPath)) {
        fprintf(stderr, "cannot read %s\n", presetPath);
        return 2;
    }
    for (const std::string& kv : sets) {
        const size_t eq = kv.find('=');
        if (eq == std::string::npos ||
            !setBehavior(cfg, kv.substr(0, eq), static_cast<uint32_t>(strtoul(kv.c_str() + eq + 1, nullptr, 10)))) {
            fprintf(stderr, "--set %s: not a behavior param the simulation takes\n", kv.c_str());
            return 2;
        }
    }
    std::vector<int> hearPct;  // empty: the matrix by name
    if (hearPath != nullptr && !loadHearing(hearPct, n, hearPath)) {
        fprintf(stderr, "cannot read %d x %d percentages from %s\n", n, n, hearPath);
        return 2;
    }
    const bool longTrain = trainMs > 0;
    if (longTrain) {
        gTrainMs = static_cast<unsigned long>(trainMs);
        gLeadInMs = 0;
    }
    if (kickMs > 0) {
        cfg.idleEnabled = false;
    }
    if (!bands.empty()) {
        gBandLowHz = static_cast<uint32_t>(rangeLow);
        gBases = (4950U - gBandLowHz) / kBinHz + 1U - (kTrainBins - 1U);
        cfg.bandPerNode = bands == "on";  // the firmware's wander
    }
    std::vector<Node> nodes(static_cast<size_t>(n));
    for (Node& node : nodes) {
        node.behavior.configure(cfg);
        node.behavior.setHeardTrainMs(static_cast<uint32_t>(gTrainMs + kTailMs));  // as the Node hands it in
        node.behavior.resetState();
        node.behavior.setRandomSource(&simRandom);
        node.behavior.seedIdleSchedule(0);
        node.behavior.setBaseGrid(gBandLowHz, kBinHz, gBases, bands.empty() ? 0U : static_cast<uint32_t>(kTrainBins));
        node.behavior.seedBaseBin(
            simRandom(gBases));  // random at boot (the decision; the roster overrides on the desk)
    }

    std::vector<Emission> emissions;
    std::vector<unsigned long> restsAt;
    const unsigned long endMs = static_cast<unsigned long>(hours * 3600000.0);
    // Pending deliveries: (time, listener, start, end)
    struct Delivery {
        unsigned long atMs;
        int listener;
        unsigned long startMs;
        unsigned long durationMs;
        int lowestBase;
        int highestBase;
    };
    std::vector<Delivery> deliveries;
    unsigned long restsBefore = 0;
    unsigned long tooLong = 0;  // occurrences dropped by --max-duration
    unsigned long pairsSampled = 0, pairsInReach = 0;  // --bands: acoustic pairs whose windows are within the radius

    for (unsigned long t = 1; t < endMs; ++t) {
        // 1. verdicts due now
        for (size_t k = 0; k < deliveries.size();) {
            if (deliveries[k].atMs <= t) {
                const Delivery d = deliveries[k];
                deliveries.erase(deliveries.begin() + static_cast<long>(k));
                Node& node = nodes[static_cast<size_t>(d.listener)];
                if (d.startMs >= node.ownEndMs) {
                    node.repeatAtMs = 0;  // someone called after this node: passed on
                }
                detection::OccurrenceVerdict v;
                v.type = detection::VerdictType::SinglePulse;
                v.accepted = v.proposalMatched = v.supportMatched = v.valid = true;
                v.primaryStartMs = d.startMs;
                v.primaryHeardAtMs = t;
                v.primaryAcceptedMs = t;
                v.primaryDurationMs = d.durationMs;
                v.primaryStrength = 9000.0f;
                v.primaryLowestBinHz = static_cast<uint16_t>(gBandLowHz + static_cast<uint32_t>(d.lowestBase) * kBinHz);
                v.primaryHighestBinHz =
                    static_cast<uint16_t>(gBandLowHz + static_cast<uint32_t>(d.highestBase) * kBinHz);
                node.behavior.handleOccurrenceVerdict(v, detection::FieldState{}, t);
            } else {
                ++k;
            }
        }
        // 2. close occurrences that no further train can join
        for (int i = 0; i < n; ++i) {
            Occurrence& o = nodes[static_cast<size_t>(i)].occ;
            bool joining = false;  // a long call still sounding that began inside this occurrence
            if (longTrain && o.open) {
                for (const HeardTrain& tr : nodes[static_cast<size_t>(i)].heardTrains) {
                    joining = joining || tr.startMs < o.endMs + kTailMs;
                }
            }
            if (o.open && !joining && t >= o.endMs + kVerdictLagMs && t - o.startMs >= kMergeMs) {
                if (maxDurationMs > 0 && (o.endMs - o.startMs) + kTailMs > maxDurationMs) {
                    ++tooLong;
                    o.open = false;
                    continue;
                }
                deliveries.push_back({t, i, o.startMs, (o.endMs - o.startMs) + kTailMs, o.lowestBase, o.highestBase});
                o.open = false;
            }
        }
        // 3. Behavior, and chirps
        for (int i = 0; i < n; ++i) {
            Node& node = nodes[static_cast<size_t>(i)];
            if (node.sounding && t >= node.soundingUntil) {
                node.sounding = false;
                node.behavior.notifyChirpFinished(t);
                node.ownEndMs = t;
                node.repeatAtMs = node.repeatsLeft > 0 ? t + repeatAfterMs : 0;
            }
            if (spellMs > 0 && t >= node.deafToMs) {  // the next spell: both lengths uniform from 0 to twice the mean
                const unsigned long gap = spellMs * (100 - spellPct) / spellPct;
                node.deafFromMs = t + simRandom(static_cast<uint32_t>(2 * gap) + 1U);
                node.deafToMs = node.deafFromMs + simRandom(static_cast<uint32_t>(2 * spellMs) + 1U);
            }
            if (node.repeatAtMs != 0 && t >= node.repeatAtMs && !node.sounding) {
                node.repeatAtMs = 0;
                --node.repeatsLeft;
                node.behavior.requestTestChirp();
            }
            if (kickMs > 0 && i == 0 && t % kickMs == 0) {
                node.behavior.requestNetworkCall();
            }
            node.behavior.update(t);
            if (!node.sounding && node.behavior.shouldStartChirp()) {
                const bool idle = strcmp(node.behavior.chirpRequestSourceName(), "idle") == 0 ||
                    strcmp(node.behavior.chirpRequestSourceName(), "call") == 0;  // --kick's call
                if (strcmp(node.behavior.chirpRequestSourceName(), "selftest") != 0) {
                    node.repeatsLeft = repeats;  // a call of its own; a repeat uses up what is left
                }
                const unsigned long span = idle ? gLeadInMs + gTrainMs : gTrainMs;
                node.behavior.notifyChirpStarted(t, span);
                node.sounding = true;
                node.soundingUntil = t + span;
                const unsigned long trainStart = t + span - gTrainMs;
                const uint32_t base = node.behavior.baseBin();  // after update(): an answer's glide is in it
                emissions.push_back({trainStart, i, idle, base});
                // every listener that hears it, unless sounding or suppressed while the train plays
                for (int j = 0; j < n; ++j) {
                    if (hearPct.empty() ? !heard(matrix, j, i)
                                        : simRandom(100) >=
                                static_cast<uint32_t>(hearPct[static_cast<size_t>(j) * nodes.size() + i])) {
                        continue;
                    }
                    Node& l = nodes[static_cast<size_t>(j)];
                    int lowest = static_cast<int>(base);
                    int highest = lowest + kTrainBins - 1;
                    if (!bands.empty()) {
                        const int mine = static_cast<int>(l.behavior.baseBin());
                        if (abs(lowest - mine) > kBandRadiusBins) {
                            continue;  // outside this listener's window
                        }
                        lowest = std::max(lowest, mine);  // only the part inside the window is seen
                        highest = std::min(highest, mine + kTrainBins - 1);
                    }
                    l.heardTrains.push_back({trainStart, trainStart + gTrainMs, lowest, highest});
                }
            }
        }
        // --bands: once a second, how many acoustic pairs have their windows within the radius
        if (!bands.empty() && t % 1000 == 0) {
            for (int i = 0; i < n; ++i) {
                for (int j = i + 1; j < n; ++j) {
                    if (!heard(matrix, i, j)) {
                        continue;
                    }
                    ++pairsSampled;
                    const int d = static_cast<int>(nodes[static_cast<size_t>(i)].behavior.baseBin()) -
                        static_cast<int>(nodes[static_cast<size_t>(j)].behavior.baseBin());
                    pairsInReach += abs(d) <= kBandRadiusBins ? 1 : 0;
                }
            }
        }
        // 4. trains whose end has come: deaf or into the listener's occurrence
        for (int j = 0; j < n; ++j) {
            Node& l = nodes[static_cast<size_t>(j)];
            for (size_t k = 0; k < l.heardTrains.size();) {
                const HeardTrain tr = l.heardTrains[k];
                if (t < tr.endMs) {
                    ++k;
                    continue;
                }
                l.heardTrains.erase(l.heardTrains.begin() + static_cast<long>(k));
                const bool deaf = (l.sounding && l.soundingUntil > tr.startMs) ||
                    l.behavior.ownEmitDetectionSuppressed(tr.startMs) ||
                    l.behavior.ownEmitDetectionSuppressed(tr.endMs) ||
                    (spellMs > 0 && tr.startMs < l.deafToMs && tr.endMs > l.deafFromMs);
                if (deaf) {
                    continue;
                }
                Occurrence& o = l.occ;
                if (o.open && (tr.startMs - o.startMs < kMergeMs || (longTrain && tr.startMs < o.endMs + kTailMs))) {
                    o.endMs = std::max(o.endMs, tr.endMs);
                    o.lowestBase = std::min(o.lowestBase, tr.lowest);
                    o.highestBase = std::max(o.highestBase, tr.highest);
                } else {
                    if (o.open && maxDurationMs > 0 && (o.endMs - o.startMs) + kTailMs > maxDurationMs) {
                        ++tooLong;
                    } else if (o.open) {
                        deliveries.push_back(
                            {t, j, o.startMs, (o.endMs - o.startMs) + kTailMs, o.lowestBase, o.highestBase});
                    }
                    o.open = true;
                    o.startMs = tr.startMs;
                    o.endMs = tr.endMs;
                    o.lowestBase = tr.lowest;
                    o.highestBase = tr.highest;
                }
            }
        }
    }
    unsigned long rests = 0;
    for (Node& node : nodes) {
        rests += node.behavior.restsEntered();
    }
    (void)restsBefore;

    if (emissionsPath != nullptr) {
        FILE* f = fopen(emissionsPath, "w");
        if (f != nullptr) {
            fprintf(f, "ms,node,idle,base\n");
            for (const Emission& e : emissions) {
                fprintf(f, "%lu,%d,%d,%lu\n", e.startMs, e.node, e.idle ? 1 : 0, static_cast<unsigned long>(e.base));
            }
            fclose(f);
        }
    }

    // --- the gate ---
    std::sort(emissions.begin(), emissions.end(),
              [](const Emission& a, const Emission& b) { return a.startMs < b.startMs; });
    struct Chain {
        size_t first, last;
    };
    std::vector<Chain> chains;
    for (size_t k = 0; k < emissions.size(); ++k) {
        if (chains.empty() || emissions[k].startMs - emissions[chains.back().last].startMs >= 3000) {
            chains.push_back({k, k});
        } else {
            chains.back().last = k;
        }
    }
    size_t ended30 = 0, ignited = 0, idleStarts = 0, lateFirst = 0, firstAnswers = 0;
    size_t roundsFirst = 0, chordsFirst = 0, roundsLast = 0, chordsLast = 0;
    double sumLen = 0.0;
    size_t maxLen = 0;
    for (const Chain& c : chains) {
        const size_t len = c.last - c.first + 1;
        sumLen += static_cast<double>(len);
        maxLen = std::max(maxLen, len);
        const unsigned long span = emissions[c.last].startMs - emissions[c.first].startMs;
        if (span <= 30000) {
            ++ended30;
        }
        if (emissions[c.first].idle) {
            ++idleStarts;
            if (len >= 2) {
                ++ignited;
                ++firstAnswers;
                if (emissions[c.first + 1].startMs - (emissions[c.first].startMs + gTrainMs) > 1000) {
                    ++lateFirst;
                }
            }
        }
        if (len >= 4) {  // chords along the chain: rounds = trains within 100 ms of each other
            const unsigned long mid = emissions[c.first].startMs + span / 2;
            size_t k = c.first;
            while (k <= c.last) {
                size_t r = k;
                while (r + 1 <= c.last && emissions[r + 1].startMs - emissions[k].startMs <= 100) {
                    ++r;
                }
                const bool chord = r > k;
                if (emissions[k].startMs < mid) {
                    ++roundsFirst;
                    chordsFirst += chord ? 1 : 0;
                } else {
                    ++roundsLast;
                    chordsLast += chord ? 1 : 0;
                }
                k = r + 1;
            }
        }
    }
    // The glide (BEH-009): distinct bases among a chain's first three trains and its last three, for chains of six
    // or more; "settled" when the last three share one base.
    size_t longChains = 0, settled = 0, distinctFirst = 0, distinctLast = 0;
    auto distinct = [&](size_t from) {
        uint32_t seen = 0;
        for (size_t k = from; k < from + 3; ++k) {
            seen |= 1U << emissions[k].base;
        }
        return static_cast<size_t>(__builtin_popcount(seen));
    };
    for (const Chain& c : chains) {
        if (c.last - c.first + 1 < 6) {
            continue;
        }
        ++longChains;
        distinctFirst += distinct(c.first);
        const size_t last = distinct(c.last - 2);
        distinctLast += last;
        settled += last == 1 ? 1 : 0;
    }
    size_t maxMinute = 0;
    for (size_t a = 0, b = 0; b < emissions.size(); ++b) {
        while (emissions[b].startMs - emissions[a].startMs >= 60000) {
            ++a;
        }
        maxMinute = std::max(maxMinute, b - a + 1);
    }
    auto pct = [](size_t num, size_t den) { return den ? 100.0 * static_cast<double>(num) / den : 0.0; };
    printf("fieldsim matrix=%s nodes=%d hours=%.1f seed=%lu %s offset=%d L=%lu jitter=%lu%s\n", matrix.c_str(), n,
           hours, seed, old ? "old(fixed answer, rest triggers 4/6)" : "level", static_cast<int>(cfg.levelOffset),
           static_cast<unsigned long>(cfg.levelMax), static_cast<unsigned long>(cfg.answerJitterMs),
           cfg.answerJitterShrinks ? " shrinking" : "");
    printf("  emissions %zu  chains %zu  mean %.1f  max %zu  rests %lu\n", emissions.size(), chains.size(),
           chains.empty() ? 0.0 : sumLen / chains.size(), maxLen, rests);
    if (maxDurationMs > 0) {
        printf("  occurrences longer than %lu ms, not heard: %lu\n", maxDurationMs, tooLong);
    }
    printf("  idle calls igniting %.0f %% (%zu / %zu)\n", pct(ignited, idleStarts), ignited, idleStarts);
    printf("  gate: chains ending within 30 s %.0f %% (>= 80)  max per minute %zu (<= 100)\n",
           pct(ended30, chains.size()), maxMinute);
    printf("  gate: chord rounds first half %.0f %% (< 25), last half %.0f %% (> first)\n",
           pct(chordsFirst, roundsFirst), pct(chordsLast, roundsLast));
    printf("  gate: first answer later than 1 s in %.0f %% of ignited calls (most)\n", pct(lateFirst, firstAnswers));
    printf("  base (glide %s): chains >= 6 trains %zu, distinct bases first 3 %.2f -> last 3 %.2f, settled %.0f %%\n",
           cfg.baseGlide ? "on" : "off", longChains, longChains ? static_cast<double>(distinctFirst) / longChains : 0.0,
           longChains ? static_cast<double>(distinctLast) / longChains : 0.0, pct(settled, longChains));
    if (!bands.empty()) {
        std::vector<size_t> perPos(gBases, 0);
        for (const Emission& e : emissions) {
            ++perPos[e.base];
        }
        printf("  bands (wander %s): acoustic pairs within %d bins %.0f %% of the time; emissions per position",
               bands.c_str(), kBandRadiusBins, pct(pairsInReach, pairsSampled));
        for (size_t k = 0; k < perPos.size(); ++k) {
            printf(" %zu", perPos[k]);
        }
        printf("\n");
    }
    return 0;
}
