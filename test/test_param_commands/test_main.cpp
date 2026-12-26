/*
Host test for the shared PARAM command handler (app/ParamCommands):
the grammar every mode answers, what a line writes and what it tells
the caller to apply, with and without a store. Output goes to stdout as on
the board; the assertions are on the fields and the result. Runs in
native-test-behavior; includes the sources it tests directly, like
test_param_registry.
*/
#include <unity.h>

#include <map>
#include <string>

#include "../../lib/ParamRegistry/src/ParamRegistry.cpp"
#include "../../lib/ParamRegistry/src/ParamRegistry.h"
#include "../../src/app/ParamBindings.h"
#include "../../src/app/ParamCommands.cpp"
#include "../../src/app/ParamIds.h"
#include "../../src/detection/features/NetworkBand.h"
#include "../../src/modes/resonant/ResonantNodeLight.h"
#include "../../src/modes/resonant/ResonantNodeSignalComposer.h"

namespace {

class MemoryStore : public param::ParamStore {
public:
    bool read(uint16_t id, param::StoredParam& out) override {
        auto it = entries.find(id);
        if (it == entries.end()) {
            return false;
        }
        out = it->second;
        return true;
    }
    bool write(const param::StoredParam& entry) override {
        entries[entry.id] = entry;
        return true;
    }
    bool erase(uint16_t id) override {
        entries.erase(id);
        return true;
    }
    bool clear() override {
        entries.clear();
        ++clears;
        return true;
    }
    std::map<uint16_t, param::StoredParam> entries;
    int clears = 0;
};

detection::ScalarTransientConfig scalar;
BehaviorGateConfig behavior;

param::ParamRegistry makeRegistry() {
    param::ParamRegistry r;
    r.setGroupNamer(param::moduleNameForGroup);
    param::describeParams(r, scalar);
    param::describeParams(r, behavior);
    r.captureDefaults();
    return r;
}

param::ParamCommandResult run(const param::ParamRegistry& r, const char* line, param::ParamStore* store = nullptr) {
    return param::handleParamCommand(line, r, store, Serial);
}

}  // namespace

void setUp() {
    scalar = detection::ScalarTransientConfig();
    behavior = BehaviorGateConfig();
}
void tearDown() {}

void test_bindings_register_every_field_once() {
    param::ParamRegistry r = makeRegistry();
    TEST_ASSERT_EQUAL_UINT32(19 + 37,
                             r.count());  // detection.scalar_* (the seven onset points included) + behavior.*
    TEST_ASSERT_NOT_NULL(r.find("detection.scalar_onset_threshold"));
    TEST_ASSERT_NOT_NULL(r.find("detection.scalar_max_gap_ms"));
    TEST_ASSERT_NOT_NULL(r.find("behavior.rest_ms"));
    TEST_ASSERT_NULL(r.find("detection.scalar_observed_stream"));  // the profile's, not a param
    TEST_ASSERT_EQUAL_STRING("detection", r.groupName(r.find("detection.scalar_cooldown_ms")->group));
    TEST_ASSERT_EQUAL_STRING("behavior", r.groupName(r.find("behavior.call_enabled")->group));
}

// Every param the Node registers fits the registry: an add past kMaxParams is refused, and the param is gone from
// PARAM LIST and the stored values, the last-described (light.*) first, with only a boot count to say so.
// NodeSwitches (ResonantNodeParams.h, three params) needs the board's NVS header, so its three are counted by hand.
void test_node_params_fit_the_registry() {
    param::ParamRegistry r;
    detection::ScalarTransientConfig sc;
    NetworkBand band;
    NodeSignalComposer::Values out;
    BehaviorGateConfig b;
    detection::InspectionLimits limits;
    NodeLight::Values light;
    param::describeParams(r, sc);
    param::describeParams(r, band);
    param::describeParams(r, out);
    param::describeParams(r, b);
    param::describeParams(r, limits);
    param::describeParams(r, light);
    const size_t kNodeSwitches = 3;
    TEST_ASSERT_EQUAL_UINT32(0, r.refusedAdds());
    TEST_ASSERT_TRUE(r.count() + kNodeSwitches <= param::ParamRegistry::kMaxParams);
    TEST_ASSERT_NOT_NULL(r.find("light.idle_dip_hold_ms"));
}

// decisions/2026-12-18-onset-per-pitch.md: a straight line between the set points, the nearest outside, the shared
// onset when none is set or there is no bin.
void test_onset_per_pitch_interpolates_between_set_points() {
    param::ParamRegistry r = makeRegistry();
    scalar.onsetDetectionThreshold = 2000.0f;
    TEST_ASSERT_EQUAL_FLOAT(2000.0f, detection::onsetThresholdAt(scalar, 2750));
    run(r, "PARAM SET detection.scalar_onset_2500 3000");
    run(r, "PARAM SET detection.scalar_onset_3500 5000");
    TEST_ASSERT_EQUAL_FLOAT(3000.0f, detection::onsetThresholdAt(scalar, 2000));  // below: nearest set point
    TEST_ASSERT_EQUAL_FLOAT(3000.0f, detection::onsetThresholdAt(scalar, 2500));
    TEST_ASSERT_EQUAL_FLOAT(3500.0f, detection::onsetThresholdAt(scalar, 2750));  // 3000 is not set: 2500..3500
    TEST_ASSERT_EQUAL_FLOAT(5000.0f, detection::onsetThresholdAt(scalar, 3750));  // above: nearest set point
    TEST_ASSERT_EQUAL_FLOAT(2000.0f, detection::onsetThresholdAt(scalar, 0));  // no band: the shared onset
    run(r, "PARAM SET detection.scalar_onset_3000 4800");
    TEST_ASSERT_EQUAL_FLOAT(3900.0f, detection::onsetThresholdAt(scalar, 2750));
    TEST_ASSERT_EQUAL_FLOAT(4900.0f, detection::onsetThresholdAt(scalar, 3250));
    run(r, "PARAM SET detection.scalar_onset_2750 3200");  // a dip between 2500 and 3000 is its own point
    TEST_ASSERT_EQUAL_FLOAT(3200.0f, detection::onsetThresholdAt(scalar, 2750));
    TEST_ASSERT_EQUAL_FLOAT(3100.0f, detection::onsetThresholdAt(scalar, 2625));
}

void test_set_writes_the_field_and_names_the_group() {
    param::ParamRegistry r = makeRegistry();
    const param::ParamCommandResult result = run(r, "PARAM SET detection.scalar_onset_threshold 2000");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::Group), static_cast<int>(result.effect));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(param::ModuleId::Detection), result.group);
    TEST_ASSERT_EQUAL_FLOAT(2000.0f, scalar.onsetDetectionThreshold);

    const param::ParamCommandResult b = run(r, "param set behavior.wait_after_heard_ms 250");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(param::ModuleId::Behavior), b.group);
    TEST_ASSERT_EQUAL_UINT32(250, behavior.waitAfterHeardMs);
}

void test_refused_set_changes_nothing() {
    param::ParamRegistry r = makeRegistry();
    const uint32_t before = scalar.cooldownAfterOnsetMs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(param::ParamCommandEffect::None),
        static_cast<int>(run(r, "PARAM SET detection.scalar_cooldown_ms 99999").effect));  // out of range
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(param::ParamCommandEffect::None),
        static_cast<int>(run(r, "PARAM SET detection.scalar_cooldown_ms 12x").effect));  // parse error
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(param::ParamCommandEffect::None),
        static_cast<int>(run(r, "PARAM SET detection.scalar_cooldown_ms 10 junk").effect));  // two values
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::None),
                          static_cast<int>(run(r, "PARAM SET detection.nothing 1").effect));
    TEST_ASSERT_EQUAL_UINT32(before, scalar.cooldownAfterOnsetMs);
    // The Analyzer's old key=value form and a bare verb write nothing either.
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::None),
                          static_cast<int>(run(r, "PARAM scalar_onset_threshold=2000").effect));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::None), static_cast<int>(run(r, "PARAM").effect));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::None),
                          static_cast<int>(run(r, "PARAM STATUS").effect));
}

void test_reset_without_a_store_restores_the_defaults() {
    param::ParamRegistry r = makeRegistry();
    run(r, "PARAM SET detection.scalar_release_threshold 500");
    run(r, "PARAM SET behavior.rest_ms 1");
    const param::ParamCommandResult result = run(r, "PARAM RESET");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::AllGroups), static_cast<int>(result.effect));
    TEST_ASSERT_EQUAL_FLOAT(detection::ScalarTransientConfig().onsetReleaseThreshold, scalar.onsetReleaseThreshold);
    TEST_ASSERT_EQUAL_UINT32(BehaviorGateConfig().restMs, behavior.restMs);
}

void test_save_and_load_need_a_store() {
    param::ParamRegistry r = makeRegistry();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::None),
                          static_cast<int>(run(r, "PARAM SAVE").effect));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::None),
                          static_cast<int>(run(r, "PARAM LOAD").effect));

    MemoryStore store;
    run(r, "PARAM SET detection.scalar_min_peak_strength 123", &store);
    run(r, "PARAM SAVE", &store);
    TEST_ASSERT_EQUAL_UINT32(1, store.entries.size());  // only the value that differs from its default (PAR-018)
    scalar.minTransientPeakStrength = 1.0f;  // drift the field; LOAD puts the stored value back
    const param::ParamCommandResult loaded = run(r, "PARAM LOAD", &store);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(param::ParamCommandEffect::AllGroups), static_cast<int>(loaded.effect));
    TEST_ASSERT_EQUAL_FLOAT(123.0f, scalar.minTransientPeakStrength);
    // LOAD also undoes a live change of a param that has no stored entry (SAVE keeps only what differs).
    scalar.onsetReleaseThreshold = scalar.onsetReleaseThreshold + 1.0f;
    run(r, "PARAM LOAD", &store);
    TEST_ASSERT_EQUAL_FLOAT(detection::ScalarTransientConfig().onsetReleaseThreshold, scalar.onsetReleaseThreshold);
    // RESET clears the store too.
    run(r, "PARAM RESET", &store);
    TEST_ASSERT_EQUAL_INT(1, store.clears);
    TEST_ASSERT_EQUAL_UINT32(0, store.entries.size());
    TEST_ASSERT_EQUAL_FLOAT(detection::ScalarTransientConfig().minTransientPeakStrength,
                            scalar.minTransientPeakStrength);
}

// A full table is said wherever somebody would look for the missing param, not only at boot.
std::string said(const param::ParamRegistry& r, const char* line, param::ParamStore* store) {
    std::string text;
    Print::capture() = &text;
    run(r, line, store);
    Print::capture() = nullptr;
    return text;
}

void test_a_refused_add_is_said_in_the_replies() {
    const char* kSays = "PARAM ERR refused_add count=2 last=x.last";
    const char* lines[] = {"PARAM LIST", "PARAM DUMP",       "PARAM SAVE",
                           "PARAM LOAD", "PARAM GET x.last", "PARAM SET x.last 1"};
    static uint16_t field[param::ParamRegistry::kMaxParams + 2];
    static char paths[param::ParamRegistry::kMaxParams + 2][8];
    param::ParamRegistry full;
    for (size_t i = 0; i < param::ParamRegistry::kMaxParams; ++i) {
        snprintf(paths[i], sizeof(paths[i]), "x.%u", static_cast<unsigned>(i));
        TEST_ASSERT_TRUE(full.addUInt16Raw(static_cast<uint16_t>(i), 0, paths[i], &field[i], 0, 1));
    }
    TEST_ASSERT_FALSE(full.addUInt16Raw(9000, 0, "x.more", &field[0], 0, 1));
    TEST_ASSERT_FALSE(full.addUInt16Raw(9001, 0, "x.last", &field[0], 0, 1));
    full.captureDefaults();
    param::ParamRegistry fits = makeRegistry();
    MemoryStore store;
    for (const char* line : lines) {
        TEST_ASSERT_TRUE_MESSAGE(said(full, line, &store).find(kSays) != std::string::npos, line);
        TEST_ASSERT_TRUE_MESSAGE(said(fits, line, &store).find("PARAM ERR") == std::string::npos, line);
    }
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_bindings_register_every_field_once);
    RUN_TEST(test_node_params_fit_the_registry);
    RUN_TEST(test_onset_per_pitch_interpolates_between_set_points);
    RUN_TEST(test_set_writes_the_field_and_names_the_group);
    RUN_TEST(test_refused_set_changes_nothing);
    RUN_TEST(test_reset_without_a_store_restores_the_defaults);
    RUN_TEST(test_save_and_load_need_a_store);
    RUN_TEST(test_a_refused_add_is_said_in_the_replies);
    return UNITY_END();
}
