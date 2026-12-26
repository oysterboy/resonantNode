#pragma once

#include <stddef.h>
#include <stdint.h>

#include <memory>

class Print;

/*
ParamRegistry (lib/ParamRegistry, PAR-016)

Flat, fixed-capacity table of bound fields. A module registers a pointer to
one of its own tuning fields under a public dotted path; the registry owns
lookup, parsing, range validation, and writing the field. The owning module
still decides what the value means and how to apply it after a change.

This is intentionally not a generic config framework: no dynamic allocation,
no nested schemas. Serial PARAM commands are the only transport today.
Persistence (PAR-010/011) goes through a ParamStore the app supplies (NVS on
the Node); the registry decides what an entry holds and when it is valid. A later transport (VEKTOR) should route through the same
find()/applyValue() path rather than touching module fields directly, so the
path vocabulary doubles as the future external resource identity.

The library knows no app vocabulary. A binding carries an opaque numeric id
and group tag; the app defines both (its ParamId and ModuleId enums) and
names the groups through setGroupNamer(). The templated add*() overloads take
the app's enums directly. Nothing here includes the app's headers.
*/
namespace param {

enum class ParamType : uint8_t {
    UInt16,
    UInt32,
    Float,
    Bool,
};

enum class ParamSetStatus : uint8_t {
    Ok,
    UnknownParam,
    ParseError,
    OutOfRange,
};

const char* paramSetStatusName(ParamSetStatus status);
const char* paramTypeName(ParamType type);

struct ParamBinding {
    uint16_t id;
    uint8_t group;
    ParamType type;
    const char* path;
    void* field;
    // Float bounds; the unsigned types use the integer bounds below, so a
    // uint32 range is checked without a float round-trip.
    float minValue;
    float maxValue;
    uint32_t minUnsigned;
    uint32_t maxUnsigned;
    // The field's value at captureDefaults(), as raw bits (see valueBits()).
    uint32_t defaultBits;
};

// One persisted param (PAR-010): the value and the firmware default it was
// saved against, both as raw bits of the binding's type (a float's bit
// pattern, an unsigned value, a bool as 0/1).
struct StoredParam {
    static constexpr uint8_t kVersion = 1;
    uint8_t version;
    uint8_t type;  // ParamType
    uint16_t id;
    uint32_t valueBits;
    uint32_t savedDefaultBits;
};

// The app's storage backend, keyed by the binding's id (stable, never reused).
class ParamStore {
public:
    virtual ~ParamStore() = default;
    // False when there is no entry for id or it cannot be read whole.
    virtual bool read(uint16_t id, StoredParam& out) = 0;
    virtual bool write(const StoredParam& entry) = 0;
    // Removes the entry of one id; true when none is left.
    virtual bool erase(uint16_t id) = 0;
    // Removes every entry, also those of ids no longer registered.
    virtual bool clear() = 0;
};

struct ParamLoadReport {
    size_t stored = 0;   // entries found for a registered id
    size_t applied = 0;  // written into the field
    size_t stale = 0;    // saved against a default the firmware no longer has
    size_t invalid = 0;  // wrong version or type, or out of range: field kept
};

struct ParamSaveReport {
    size_t written = 0;
    size_t unchanged = 0;  // the store already held this entry (or none is needed): not rewritten
    size_t removed = 0;    // a stored entry dropped because the value is the firmware default again
    size_t failed = 0;
};

class ParamRegistry {
public:
    // The Node registers the most; test_param_commands checks that they fit. An add past the cap, on a duplicate path
    // or id, or without memory for the table is refused and counted (refusedAdds), and every mode prints the count at
    // boot and with its PARAM replies: a param dropped silently from PARAM LIST is what review 2026-11-05 L15 found could
    // happen.
    static constexpr size_t kMaxParams = 128;
    using GroupNamer = const char* (*)(uint8_t group);

    // Raw registration. Rejects a null path or field, a duplicate path, a
    // duplicate id, and a full table.
    bool addUInt16Raw(uint16_t id, uint8_t group, const char* path, uint16_t* field, uint16_t minValue,
                      uint16_t maxValue);
    bool addUInt32Raw(uint16_t id, uint8_t group, const char* path, uint32_t* field, uint32_t minValue,
                      uint32_t maxValue);
    bool addFloatRaw(uint16_t id, uint8_t group, const char* path, float* field, float minValue, float maxValue);
    bool addBoolRaw(uint16_t id, uint8_t group, const char* path, bool* field);

    // The app's enums (any type convertible by static_cast to the tag widths).
    template <typename Id, typename Group>
    bool addUInt16(Id id, Group group, const char* path, uint16_t* field, uint16_t minValue, uint16_t maxValue) {
        return addUInt16Raw(static_cast<uint16_t>(id), static_cast<uint8_t>(group), path, field, minValue, maxValue);
    }
    template <typename Id, typename Group>
    bool addUInt32(Id id, Group group, const char* path, uint32_t* field, uint32_t minValue, uint32_t maxValue) {
        return addUInt32Raw(static_cast<uint16_t>(id), static_cast<uint8_t>(group), path, field, minValue, maxValue);
    }
    template <typename Id, typename Group>
    bool addFloat(Id id, Group group, const char* path, float* field, float minValue, float maxValue) {
        return addFloatRaw(static_cast<uint16_t>(id), static_cast<uint8_t>(group), path, field, minValue, maxValue);
    }
    template <typename Id, typename Group>
    bool addBool(Id id, Group group, const char* path, bool* field) {
        return addBoolRaw(static_cast<uint16_t>(id), static_cast<uint8_t>(group), path, field);
    }

    void setGroupNamer(GroupNamer namer) { _groupNamer = namer; }
    const char* groupName(uint8_t group) const;

    size_t count() const { return _count; }
    // Adds refused since construction (null path or field, duplicate path or id, a full table) and the path of
    // the last one ("" for a null path).
    size_t refusedAdds() const { return _refused; }
    const char* lastRefusedPath() const { return _lastRefusedPath; }
    // The i-th binding in registration order (i < count()).
    const ParamBinding& at(size_t index) const { return _bindings[index]; }
    const ParamBinding* find(const char* path) const;
    // The bound field's current value as a number (bool as 0/1), for
    // snapshots and comparisons by the app.
    double numericValue(const ParamBinding& binding) const;

    // Parses valueText per the binding's type and writes the bound field on
    // success. Returns why it was rejected otherwise. Never touches fields
    // outside this binding. Unsigned types reject a sign ("-1" used to wrap)
    // and values past uint32.
    ParamSetStatus applyValue(const ParamBinding& binding, const char* valueText) const;

    void printValue(Print& out, const ParamBinding& binding) const;

    // Persistence (PAR-010/011, decisions/2026-10-23-param-persistence-save-
    // only.md). captureDefaults() records every field's current value as its
    // firmware default; call it once the fields hold their defaults.
    void captureDefaults();
    uint32_t valueBits(const ParamBinding& binding) const;
    bool isDefault(const ParamBinding& binding) const { return valueBits(binding) == binding.defaultBits; }
    // Writes the captured defaults back into every field.
    void restoreDefaults() const;
    // Stores every registered param whose value differs from the firmware default and drops the stored entry of one
    // that equals it, so a later firmware default is not hidden by a value nobody chose (PAR-018). An entry the store
    // already holds as is is not rewritten (flash wear, and SAVE stays short).
    ParamSaveReport save(ParamStore& store) const;
    // Reads every registered param's entry and writes the valid ones into the
    // fields: a stored value wins over the default. Prints a line per value
    // that differs from the firmware default (PARAM load ...), per stale
    // entry (PARAM stale ...) and per invalid entry.
    ParamLoadReport load(ParamStore& store, Print& out) const;

    // PARAM LIST: one line per registered param, no values.
    void list(Print& out) const;
    // PARAM DUMP: one line per registered param, with current values.
    void dump(Print& out) const;

private:
    bool addBinding(const ParamBinding& binding);
    bool bindingAddable(const ParamBinding& binding) const;
    bool bitsInRange(const ParamBinding& binding, uint32_t bits) const;
    void writeBits(const ParamBinding& binding, uint32_t bits) const;
    void printBits(Print& out, const ParamBinding& binding, uint32_t bits) const;

    // kMaxParams entries (32 bytes each on the board), on the heap from the first add on: static DRAM is full on the
    // lr2 image. One block that is never freed or grown, so it leaves no holes.
    std::unique_ptr<ParamBinding[]> _bindings;
    size_t _count = 0;
    size_t _refused = 0;
    const char* _lastRefusedPath = "";
    GroupNamer _groupNamer = nullptr;
};

}  // namespace param
