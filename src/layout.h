#ifndef GREENEYE_LAYOUT_H
#define GREENEYE_LAYOUT_H
// Game layout table (patch simulator, tools/patchsim/DESIGN.md).
//
// Every game value a mod depends on (struct offset, record size, id, function, global) is declared once in the
// mod's layout table, with the resolver that finds it in the running build: two code sites that must agree, the
// game's reflection data, a signature, an immediate read from code, or (only with a reason) a fixed number. A
// resolver that fails gives "missing", never a fallback number. Each value names the features that need it; a
// feature with a missing value is off, the rest of the mod keeps working, and the mod tells the player once.
//
// The same table code runs in the game (layout::GameSource, through the Greeneye Loader's find/read) and offline
// against a stored game exe (tools/patchsim/replay), so every patch, real or simulated, can be replayed.
//
// Header-only (an include guard, not #pragma once: the replay sees several mods' copies); mods keep a copy in src (common/layout.h is the master; tools/patchsim/run.py checks the copies).
#include <windows.h>
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace layout {

// Where the game's bytes are: the exe image (mapped and relocated), and how to scan its code.
struct Source {
    uint8_t* base = nullptr;                                   // image base
    size_t size = 0;                                           // SizeOfImage
    uint8_t* (*find)(const char* pattern) = nullptr;           // the unique match in code, or null
    void (*read)(const void* p, void* out, size_t n) = nullptr; // the bytes at p as the exe had them
    void (*log)(const char* line) = nullptr;
};

enum class Kind : uint8_t { Code, Code1, Field, Size, Function, Global, Imm, Fixed, Derived };
enum class State : uint8_t { Found, Missing, Fixed };

struct Value {
    std::string name;
    Kind kind;
    State state;
    uint64_t value = 0;    // offsets / sizes / ids; for Function and Global: the RVA
    std::string features;  // comma-separated feature ids that need this value
    std::string detail;    // why it is missing, or the reason for a fixed value
    std::vector<uint32_t> sites; // RVAs the value was read from (the int32, or the match), for the mutation tier
    uint8_t width = 4;           // bytes read at each site (code reads)
    std::vector<uint32_t> matches; // RVAs where each pattern matched (its first byte)
};

struct Feature {
    std::string id, label;
    bool forcedOff = false;
    std::string why; // first missing value
    std::vector<std::string> needs; // features this one runs on (Requires): off when any of them is off
};

inline const char* KindName(Kind k)
{
    static const char* names[] = {"code", "code1", "field", "size", "function", "global", "imm", "fixed", "derived"};
    return names[static_cast<int>(k)];
}

class Table {
public:
    explicit Table(const Source& source, const char* mod) : src_(source), mod_(mod) {}

    // ---- features ----
    void Declare(const char* id, const char* label) { features_.push_back({id, label}); }
    // feature runs on top of the features in needs (comma list): it is off whenever one of them is off. Declare the
    // mod's own "x && y" here, so On, Report and the offline replay (Json) all score the state the mod really uses.
    void Requires(const char* feature, const char* needs)
    {
        for (auto& f : features_) {
            if (f.id != feature) continue;
            std::string_view list(needs);
            while (!list.empty()) {
                const size_t comma = list.find(',');
                std::string_view one = list.substr(0, comma);
                while (!one.empty() && one.front() == ' ') one.remove_prefix(1);
                while (!one.empty() && one.back() == ' ') one.remove_suffix(1);
                if (!one.empty()) f.needs.emplace_back(one);
                if (comma == std::string_view::npos) break;
                list.remove_prefix(comma + 1);
            }
        }
    }

    // ---- resolvers (each returns 0 / null when missing) ----

    // A struct offset read from two code sites (each pattern's int32 at index). Both must be found and agree, and the
    // value must lie in [lo, hi]. Patterns come from tools/patchcheck/dispsig.py.
    uint64_t Code(const char* name, const char* features, const char* p1, int i1, const char* p2, int i2,
                  uint64_t lo = 1, uint64_t hi = 0x1000000)
    {
        int64_t a = ReadInt(p1, i1, 4), b = ReadInt(p2, i2, 4);
        char why[96] = "";
        if (a < 0 || b < 0)
            snprintf(why, sizeof(why), "code site %s not found", a < 0 ? "1" : "2");
        else if (a != b)
            snprintf(why, sizeof(why), "code sites disagree (0x%llx / 0x%llx)", (unsigned long long)a, (unsigned long long)b);
        else if (uint64_t(a) < lo || uint64_t(a) > hi)
            snprintf(why, sizeof(why), "0x%llx out of range", (unsigned long long)a);
        return Put(name, Kind::Code, features, *why ? -1 : a, why);
    }

    // One code site only (weaker: rated lower by the simulator). width 1, 2 or 4 (unsigned), 8.
    uint64_t Code1(const char* name, const char* features, const char* p, int index, int width = 4,
                   uint64_t lo = 1, uint64_t hi = 0x1000000)
    {
        int64_t a = ReadInt(p, index, width);
        char why[64] = "";
        if (a < 0) snprintf(why, sizeof(why), "code site not found");
        else if (uint64_t(a) < lo || uint64_t(a) > hi) snprintf(why, sizeof(why), "0x%llx out of range", (unsigned long long)a);
        return Put(name, Kind::Code1, features, *why ? -1 : a, why);
    }

    // An immediate (id, record size, hash) read from one code site; any value is allowed in [lo, hi].
    uint64_t Imm(const char* name, const char* features, const char* p, int index, int width, uint64_t lo, uint64_t hi)
    {
        int64_t a = ReadInt(p, index, width);
        char why[64] = "";
        if (a < 0) snprintf(why, sizeof(why), "code site not found");
        else if (uint64_t(a) < lo || uint64_t(a) > hi) snprintf(why, sizeof(why), "0x%llx out of range", (unsigned long long)a);
        return Put(name, Kind::Imm, features, *why ? -1 : a, why);
    }

    // A field offset by name from the game's reflection: "keen::Type", "a.b.c" (a path through member types).
    uint64_t Field(const char* name, const char* features, const char* type, const char* path)
    {
        std::string why;
        const int64_t v = FieldOffset(type, path, why) ? int64_t(FieldResult()) : -1;
        return Put(name, Kind::Field, features, v, why.c_str());
    }

    // A field of container, where container is a type somewhere inside root (members followed up to 6 levels down, the
    // first one found), by the game's reflection: ("keen::FbUiBundle", "keen::FbUiFancyBox", "frame").
    uint64_t FieldIn(const char* name, const char* features, const char* root, const char* container, const char* field)
    {
        const uint8_t* d = TypeDesc(root);
        const int64_t v = d ? FindIn(d, container, field, 6) : -1;
        return Put(name, Kind::Field, features, v, d ? "field not in the game" : "type not in the game");
    }

    // An enum member's value by name from the game's reflection ("keen::HudScreenType", "InGame").
    uint64_t Enum(const char* name, const char* features, const char* type, const char* member)
    {
        return Put(name, Kind::Field, features, EnumValue(type, member), "enum member not in the game");
    }

    // A value read at a fixed place inside a found function: the bytes at fn + at must be guard ("48 8B 99", ?? allowed),
    // then the unsigned int at fn + at + index (width 1/2/4). For code whose surrounding bytes are checked instead of a
    // signature of its own (a function that changes shape loses the guard and the value goes missing).
    uint64_t At(const char* name, const char* features, uint8_t* fn, size_t at, const char* guard, int index, int width = 4,
                uint64_t lo = 1, uint64_t hi = 0x1000000)
    {
        int64_t v = -1;
        const char* why = "function not found";
        if (fn) {
            why = "guard bytes differ";
            if (CountIn(fn + at, PatternLength(guard), guard) == 1) {
                matches_.push_back(uint32_t(fn + at - src_.base));
                pending_.push_back(uint32_t(fn + at + index - src_.base));
                pendingWidth_ = uint8_t(width);
                uint64_t raw = 0;
                src_.read(fn + at + index, &raw, size_t(width));
                v = int64_t(raw);
                why = "out of range";
                if (uint64_t(v) < lo || uint64_t(v) > hi) v = -1;
            }
        }
        return Put(name, Kind::Code1, features, v, why);
    }

    // Every "call rel32" to target inside the function fn (its first 0x4000 bytes that belong to it), in order: up to max
    // of them in out; returns how many there are. For hooks on call sites, found by what they call instead of where.
    int CallsIn(uint8_t* fn, const uint8_t* target, uint8_t** out, int max) const
    {
        if (!fn || !target) return 0;
        std::vector<uint8_t> code(0x4000);
        const size_t n = (std::min)(code.size(), size_t(src_.base + src_.size - fn));
        src_.read(fn, code.data(), n);
        const uint8_t* owner = FunctionOf(fn);
        int count = 0;
        for (size_t i = 0; i + 5 <= n; ++i) {
            if (code[i] != 0xe8) continue;
            int32_t rel = 0;
            memcpy(&rel, &code[i + 1], 4);
            if (fn + i + 5 + rel != target || FunctionOf(fn + i) != owner) continue;
            if (count < max) out[count] = fn + i;
            ++count;
        }
        return count;
    }

    // ---- helpers for a mod's own finders (they read the exe through the source, so they also run offline) ----
    // An exe section by name (".text", ".rdata").
    bool Section(const char* name, uint8_t*& start, size_t& size) const
    {
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(src_.base + reinterpret_cast<IMAGE_DOS_HEADER*>(src_.base)->e_lfanew);
        auto* sec = IMAGE_FIRST_SECTION(nt);
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
            if (strncmp(reinterpret_cast<const char*>(sec->Name), name, 8) != 0) continue;
            start = src_.base + sec->VirtualAddress;
            size = (std::min)(size_t(sec->Misc.VirtualSize), size_t(sec->SizeOfRawData));
            return true;
        }
        return false;
    }
    // How often pattern occurs in [from, from + span) (stops at 2); first: the first hit.
    int CountIn(uint8_t* from, size_t span, const char* pattern, uint8_t** first = nullptr) const
    {
        std::vector<int> pat = Parse(pattern);
        if (pat.empty() || span < pat.size() || !from || from < src_.base || from + span > src_.base + src_.size) return 0;
        std::vector<uint8_t> code(span);
        src_.read(from, code.data(), span);
        int hits = 0;
        for (size_t i = 0; i + pat.size() <= span && hits < 2; ++i) {
            size_t k = 0;
            while (k < pat.size() && (pat[k] < 0 || code[i + k] == pat[k])) ++k;
            if (k == pat.size()) { if (!hits && first) *first = from + i; ++hits; }
        }
        return hits;
    }
    static size_t PatternLength(const char* pattern) { return Parse(pattern).size(); }
    static std::vector<int> Parse(const char* pattern)
    {
        std::vector<int> pat;
        for (const char* p = pattern; *p;) {
            while (*p == ' ') ++p;
            if (!*p) break;
            if (*p == '?') { pat.push_back(-1); while (*p == '?') ++p; continue; }
            pat.push_back(int(strtoul(p, nullptr, 16)));
            while (*p && *p != ' ') ++p;
        }
        return pat;
    }

    // A reflected type's size.
    uint64_t Size(const char* name, const char* features, const char* type)
    {
        const uint8_t* d = TypeDesc(type);
        return Put(name, Kind::Size, features, d ? int64_t(Rd<uint32_t>(d, 0x40)) : -1, d ? "" : "type not in the game");
    }

    // A function: the unique match of pattern, plus delta (pattern start -> function start).
    uint8_t* Function(const char* name, const char* features, const char* pattern, int delta = 0)
    {
        uint8_t* at = src_.find ? src_.find(pattern) : nullptr;
        if (at) pending_.push_back(uint32_t(at - src_.base));
        Put(name, Kind::Function, features, at ? int64_t(at + delta - src_.base) : -1, at ? "" : "signature not found");
        return at ? at + delta : nullptr;
    }

    // The first of several signatures that matches (the game had one shape, then another).
    uint8_t* FunctionAny(const char* name, const char* features, std::initializer_list<const char*> patterns, int delta = 0)
    {
        uint8_t* at = nullptr;
        for (const char* p : patterns)
            if (!at && src_.find) at = src_.find(p);
        if (at) pending_.push_back(uint32_t(at - src_.base));
        Put(name, Kind::Function, features, at ? int64_t(at + delta - src_.base) : -1, at ? "" : "no signature matched");
        return at ? at + delta : nullptr;
    }

    // A global or function reached by a rip-relative int32 at index in pattern (the target = after the int32 + it,
    // plus extra bytes of instruction after the int32 when an immediate follows it).
    uint8_t* Global(const char* name, const char* features, const char* pattern, int index, int after = 0)
    {
        uint8_t* at = src_.find ? src_.find(pattern) : nullptr;
        uint8_t* target = nullptr;
        if (at) {
            matches_.push_back(uint32_t(at - src_.base));
            pending_.push_back(uint32_t(at + index - src_.base));
            int32_t d = 0;
            src_.read(at + index, &d, 4);
            target = at + index + 4 + after + d;
            if (target < src_.base || target >= src_.base + src_.size) target = nullptr;
        }
        Put(name, Kind::Global, features, target ? int64_t(target - src_.base) : -1, at ? (target ? "" : "target outside the exe") : "signature not found");
        return target;
    }

    // A number with no resolver yet. Allowed only with a reason; the simulator rates its features HIGH.
    uint64_t Fixed(const char* name, const char* features, uint64_t value, const char* reason)
    {
        values_.push_back({name, Kind::Fixed, State::Fixed, value, features, reason});
        return value;
    }

    // A sanity check on a found value (e.g. two values that must agree): when ok is false the value counts as missing.
    void Check(const char* name, bool ok, const char* why)
    {
        if (ok) return;
        for (auto& v : values_)
            if (v.name == name && v.state != State::Missing) { v.state = State::Missing; v.detail = why; }
    }

    // A feature switched off by the mod itself (a live check failed).
    void Off(const char* feature, const char* why)
    {
        for (auto& f : features_)
            if (f.id == feature) { f.forcedOff = true; if (f.why.empty()) f.why = why; }
    }

    // ---- anchors: a code read only counts inside the game function that surely works on that struct ----

    // The start of the function holding code (the exe's function table; chained entries followed), or null.
    uint8_t* FunctionOf(uint8_t* code) const
    {
        const RUNTIME_FUNCTION* fn = Entry(code);
        for (int depth = 0; fn && depth < 8; ++depth) {
            const uint8_t* unwind = src_.base + fn->UnwindData;
            if (!(unwind[0] >> 3 & 0x4)) return src_.base + fn->BeginAddress;
            fn = reinterpret_cast<const RUNTIME_FUNCTION*>(unwind + 4 + ((unwind[2] + 1) & ~1u) * 2);
        }
        return nullptr;
    }

    // The value's code sites must all lie in one of fns, or in a function one of them calls directly; otherwise
    // the value counts as missing (its pattern landed on some other struct with the same number).
    void Anchor(const char* name, std::initializer_list<uint8_t*> fns)
    {
        for (auto& v : values_) {
            if (v.name != name || v.state != State::Found) continue;
            for (uint32_t site : v.sites) {
                uint8_t* holder = FunctionOf(src_.base + site);
                if (!holder) holder = LeafStart(src_.base + site);
                bool ok = false;
                for (uint8_t* f : fns) ok |= f && holder && (holder == f || Calls(f, holder));
                if (!ok) { v.state = State::Missing; v.detail = "code site outside its anchor function"; break; }
            }
        }
    }

    // ---- results ----
    bool On(const char* feature) const { return OnAt(feature, 0); }

    // Log every missing value and off feature (once, after resolving). Returns the number of features off.
    int Report()
    {
        int found = 0, missing = 0, fixed = 0, off = 0;
        for (const auto& v : values_) {
            (v.state == State::Found ? found : v.state == State::Missing ? missing : fixed)++;
            if (v.state == State::Missing) Log("layout: %s missing (%s: %s), needed by %s", v.name.c_str(), KindName(v.kind), v.detail.c_str(), v.features.c_str());
        }
        for (auto& f : features_) {
            if (On(f.id.c_str())) continue;
            ++off;
            if (f.why.empty())
                for (const auto& v : values_)
                    if (v.state == State::Missing && Needs(v, f.id.c_str())) { f.why = v.name; break; }
            if (f.why.empty())
                for (const auto& n : f.needs)
                    if (!On(n.c_str())) { f.why = "needs feature '" + n + "', which is off"; break; }
            Log("layout: feature '%s' (%s) is OFF: %s", f.id.c_str(), f.label.c_str(), f.why.c_str());
        }
        Log("layout: %s: %d values found, %d fixed, %d missing; %zu features, %d off", mod_, found, fixed, missing, features_.size(), off);
        return off;
    }

    const std::vector<Value>& Values() const { return values_; }
    const std::vector<Feature>& Features() const { return features_; }
    const char* Mod() const { return mod_; }
    const Source& Src() const { return src_; }
    // The target of the "call rel32" at site, or null when site holds no call into the exe.
    uint8_t* CallTarget(uint8_t* site) const
    {
        if (!site) return nullptr;
        uint8_t b[5]{};
        src_.read(site, b, 5);
        int32_t rel = 0;
        memcpy(&rel, b + 1, 4);
        uint8_t* t = site + 5 + rel;
        return b[0] == 0xe8 && t >= src_.base && t < src_.base + src_.size ? t : nullptr;
    }
    // Record a value the mod worked out itself from found code (e.g. a call target); null/negative = missing.
    uint64_t Derived(const char* name, const char* features, int64_t v, const char* why)
    {
        return Put(name, Kind::Derived, features, v, why);
    }

    // The code sites (RVAs, width bytes each) a value the mod worked out itself was read from, so the offline patch
    // simulator can move them like a Code value's (tools/patchsim/mutate.py). Call right after the value's resolver.
    void Sites(const char* name, const std::vector<uint32_t>& rvas, uint8_t width)
    {
        for (auto it = values_.rbegin(); it != values_.rend(); ++it)
            if (it->name == name) { it->sites = rvas; it->width = width; return; }
    }

    // A one-byte number the mod works out itself (a UI command or menu action id): missing unless 1..255, so a case
    // past 0xff can never wrap around to another command's number.
    uint8_t Byte(const char* name, const char* features, int64_t v, const char* why)
    {
        const bool fits = v >= 1 && v <= 0xff;
        return uint8_t(Put(name, Kind::Derived, features, fits ? v : -1, fits ? why : v > 0xff ? "past 0xff (would wrap to another number)" : why));
    }

    // The whole table as one JSON object (the offline replay prints it).
    std::string Json() const
    {
        std::string s = "{\"mod\":\"" + std::string(mod_) + "\",\"values\":[";
        for (size_t i = 0; i < values_.size(); ++i) {
            const auto& v = values_[i];
            char buf[96];
            snprintf(buf, sizeof(buf), "\",\"value\":%llu,\"state\":\"%s\"", (unsigned long long)v.value,
                     v.state == State::Found ? "found" : v.state == State::Missing ? "missing" : "fixed");
            s += (i ? ",{" : "{") + std::string("\"name\":\"") + v.name + "\",\"kind\":\"" + KindName(v.kind) + buf +
                 ",\"features\":\"" + v.features + "\",\"detail\":\"" + Esc(v.detail) + "\",\"width\":" + std::to_string(v.width) + ",\"sites\":[";
            for (size_t k = 0; k < v.sites.size(); ++k) s += (k ? "," : "") + std::to_string(v.sites[k]);
            s += "],\"matches\":[";
            for (size_t k = 0; k < v.matches.size(); ++k) s += (k ? "," : "") + std::to_string(v.matches[k]);
            s += "]}";
        }
        s += "],\"features\":[";
        for (size_t i = 0; i < features_.size(); ++i)
            s += (i ? ",{" : "{") + std::string("\"id\":\"") + features_[i].id + "\",\"label\":\"" + Esc(features_[i].label) +
                 "\",\"on\":" + (On(features_[i].id.c_str()) ? "true" : "false") + "}";
        return s + "]}";
    }

private:
    bool OnAt(const char* feature, int depth) const
    {
        const Feature* f = FeatureOf(feature);
        if (!f || f->forcedOff || depth > 16) return false; // a cycle of Requires counts as off
        for (const auto& v : values_)
            if (v.state == State::Missing && Needs(v, feature)) return false;
        for (const auto& n : f->needs)
            if (!OnAt(n.c_str(), depth + 1)) return false;
        return true;
    }

    template <class T> static T Rd(const uint8_t* p, size_t off) { T v; memcpy(&v, p + off, sizeof(v)); return v; }

    static std::string Esc(const std::string& in)
    {
        std::string o;
        for (char c : in) { if (c == '"' || c == '\\') o += '\\'; o += c; }
        return o;
    }

    void Log(const char* fmt, ...) const
    {
        char line[512];
        va_list a;
        va_start(a, fmt);
        vsnprintf(line, sizeof(line), fmt, a);
        va_end(a);
        if (src_.log) src_.log(line);
    }

    static bool Needs(const Value& v, const char* feature)
    {
        const size_t n = strlen(feature);
        for (size_t p = 0; p < v.features.size();) {
            size_t e = v.features.find(',', p);
            if (e == std::string::npos) e = v.features.size();
            if (e - p == n && v.features.compare(p, n, feature) == 0) return true;
            p = e + 1;
        }
        return false;
    }

    const Feature* FeatureOf(const char* id) const
    {
        for (const auto& f : features_) if (f.id == id) return &f;
        return nullptr;
    }

    uint64_t Put(const char* name, Kind kind, const char* features, int64_t v, const char* why)
    {
        values_.push_back({name, kind, v < 0 ? State::Missing : State::Found, v < 0 ? 0 : uint64_t(v), features, v < 0 ? why : "", pending_, pendingWidth_, matches_});
        pending_.clear();
        matches_.clear();
        pendingWidth_ = 4;
        return v < 0 ? 0 : uint64_t(v);
    }
    std::vector<uint32_t> pending_;
    uint8_t pendingWidth_ = 4;
    std::vector<uint32_t> matches_;

    // The value at index in the unique match of pattern (unsigned, width 1/2/4/8), or -1.
    int64_t ReadInt(const char* pattern, int index, int width)
    {
        uint8_t* at = src_.find ? src_.find(pattern) : nullptr;
        if (!at) return -1;
        matches_.push_back(uint32_t(at - src_.base));
        pending_.push_back(uint32_t(at + index - src_.base));
        pendingWidth_ = uint8_t(width);
        uint64_t v = 0;
        src_.read(at + index, &v, size_t(width));
        if (width == 4) return int64_t(int32_t(uint32_t(v))) < 0 ? -1 : int64_t(uint32_t(v));
        return int64_t(v & 0x7fffffffffffffffull);
    }

    const RUNTIME_FUNCTION* Entry(uint8_t* code) const
    {
        if (!code || code < src_.base || code >= src_.base + src_.size) return nullptr;
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(src_.base + reinterpret_cast<IMAGE_DOS_HEADER*>(src_.base)->e_lfanew);
        const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
        auto* table = reinterpret_cast<const RUNTIME_FUNCTION*>(src_.base + dir.VirtualAddress);
        const size_t count = dir.Size / sizeof(RUNTIME_FUNCTION);
        const uint32_t rva = uint32_t(code - src_.base);
        size_t lo = 0, hi = count;
        while (lo < hi) {
            const size_t mid = (lo + hi) / 2;
            if (table[mid].EndAddress <= rva) lo = mid + 1;
            else hi = mid;
        }
        return lo < count && table[lo].BeginAddress <= rva ? &table[lo] : nullptr;
    }
    // A leaf function (no entry in the function table): the code after the int3 padding before it, near by.
    uint8_t* LeafStart(uint8_t* code) const
    {
        uint8_t before[0x40]{};
        if (!code || code - src_.base < 0x40) return nullptr;
        src_.read(code - 0x40, before, sizeof(before));
        for (int i = 0x3f; i >= 1; --i)
            if (before[i] == 0xcc && before[i - 1] == 0xcc) return code - 0x40 + i + 1;
        return nullptr;
    }
    // fn calls target directly ("call rel32" anywhere in fn's first 0x4000 bytes that still belong to fn).
    bool Calls(uint8_t* fn, uint8_t* target) const
    {
        std::vector<uint8_t> code(0x4000);
        const size_t n = (std::min)(code.size(), size_t(src_.base + src_.size - fn));
        src_.read(fn, code.data(), n);
        for (size_t i = 0; i + 5 <= n; ++i) {
            if (code[i] != 0xe8) continue;
            int32_t rel = 0;
            memcpy(&rel, &code[i + 1], 4);
            if (fn + i + 5 + rel == target && (FunctionOf(fn + i) == fn || !FunctionOf(fn + i))) return true;
        }
        return false;
    }

    // ---- the game's reflection (keen:: type descriptors in .rdata/.data; see FindMod/src/reflect.h) ----
    bool InImage(uint64_t p, uint64_t n) const
    {
        const uint64_t lo = uint64_t(src_.base), hi = lo + src_.size;
        return p >= lo && n < 0x100000 && p + n + 1 <= hi;
    }
    bool Text(uint64_t p, uint64_t n, std::string_view& out) const
    {
        if (!n || n >= 300 || !InImage(p, n)) return false;
        auto* s = reinterpret_cast<const char*>(p);
        if (s[n] != 0) return false;
        for (uint64_t i = 0; i < n; ++i)
            if (uint8_t(s[i]) < 32 || uint8_t(s[i]) >= 127) return false;
        out = std::string_view(s, n);
        return true;
    }
    void IndexTypes()
    {
        if (indexed_) return;
        indexed_ = true;
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(src_.base + reinterpret_cast<IMAGE_DOS_HEADER*>(src_.base)->e_lfanew);
        auto* sec = IMAGE_FIRST_SECTION(nt);
        for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++sec) {
            if (memcmp(sec->Name, ".rdata", 6) != 0 && memcmp(sec->Name, ".data\0", 6) != 0) continue;
            const uint8_t* p = src_.base + sec->VirtualAddress;
            const size_t size = (std::min)(size_t(sec->Misc.VirtualSize), size_t(sec->SizeOfRawData));
            for (size_t off = 0; off + 0x60 <= size; off += 8) {
                const uint64_t fullLen = Rd<uint64_t>(p, off + 0x28);
                if (fullLen <= 8 || fullLen >= 300) continue;
                std::string_view full, nm;
                if (!Text(Rd<uint64_t>(p, off + 0x20), fullLen, full) || full.compare(0, 6, "keen::") != 0) continue;
                if (!Text(Rd<uint64_t>(p, off), Rd<uint64_t>(p, off + 8), nm)) continue;
                types_.emplace(full, p + off);
            }
        }
        Log("layout: %zu game types indexed", types_.size());
    }
    const uint8_t* TypeDesc(const char* type)
    {
        IndexTypes();
        auto it = types_.find(type);
        return it == types_.end() ? nullptr : it->second;
    }
    bool Member(const uint8_t* desc, std::string_view name, uint64_t& offset, const uint8_t*& type) const
    {
        const uint32_t kind = Rd<uint32_t>(desc, 0x4c) & 0xff;
        if (kind == 0x0c || kind == 0x0d) return false;
        const uint32_t count = Rd<uint32_t>(desc, 0x48);
        const uint64_t members = Rd<uint64_t>(desc, 0x58);
        if (!count || count > 2000 || !InImage(members, 0x30ull * count)) return false;
        for (uint32_t i = 0; i < count; ++i) {
            const auto* m = reinterpret_cast<const uint8_t*>(members) + 0x30ull * i;
            std::string_view n;
            if (!Text(Rd<uint64_t>(m, 0), Rd<uint64_t>(m, 8), n) || n != name) continue;
            offset = Rd<uint64_t>(m, 0x18);
            const uint64_t t = Rd<uint64_t>(m, 0x10);
            type = InImage(t, 0x60) ? reinterpret_cast<const uint8_t*>(t) : nullptr;
            return offset < 0x1000000;
        }
        return false;
    }
    int64_t FindIn(const uint8_t* desc, const char* container, const char* field, int depth) const
    {
        if (!desc || !InImage(uint64_t(desc), 0x60)) return -1;
        const uint32_t kind = Rd<uint32_t>(desc, 0x4c) & 0xff;
        const uint32_t count = Rd<uint32_t>(desc, 0x48);
        const uint64_t members = Rd<uint64_t>(desc, 0x58);
        if (kind == 0x0c || kind == 0x0d || !count || count > 2000 || !InImage(members, 0x30ull * count)) return -1;
        std::string_view self;
        const bool here = Text(Rd<uint64_t>(desc, 0x20), Rd<uint64_t>(desc, 0x28), self) && self == container;
        for (uint32_t i = 0; i < count; ++i) {
            const auto* m = reinterpret_cast<const uint8_t*>(members) + 0x30ull * i;
            const uint64_t offset = Rd<uint64_t>(m, 0x18);
            if (offset > 0x4000000) return -1;
            if (here) {
                std::string_view n;
                if (Text(Rd<uint64_t>(m, 0), Rd<uint64_t>(m, 8), n) && n == field) return int64_t(offset);
                continue;
            }
            if (depth <= 0) continue;
            const uint64_t t = Rd<uint64_t>(m, 0x10);
            const int64_t inner = InImage(t, 0x60) ? FindIn(reinterpret_cast<const uint8_t*>(t), container, field, depth - 1) : -1;
            if (inner >= 0) return int64_t(offset) + inner;
        }
        return -1;
    }
    int64_t EnumValue(const char* type, const char* member)
    {
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(src_.base + reinterpret_cast<IMAGE_DOS_HEADER*>(src_.base)->e_lfanew);
        auto* sec = IMAGE_FIRST_SECTION(nt);
        for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++sec) {
            if (memcmp(sec->Name, ".rdata", 6) != 0 && memcmp(sec->Name, ".data\0", 6) != 0) continue;
            const uint8_t* p = src_.base + sec->VirtualAddress;
            const size_t size = (std::min)(size_t(sec->Misc.VirtualSize), size_t(sec->SizeOfRawData));
            for (size_t off = 0; off + 0x68 <= size; off += 8) {
                std::string_view full;
                const uint64_t len = Rd<uint64_t>(p, off + 0x28);
                if (len != strlen(type) || !Text(Rd<uint64_t>(p, off + 0x20), len, full) || full != type) continue;
                const uint32_t count = Rd<uint32_t>(p, off + 0x48), kind = Rd<uint32_t>(p, off + 0x4c) & 0xff;
                const uint64_t members = Rd<uint64_t>(p, off + 0x60);
                if ((kind != 0x0c && kind != 0x0d) || !count || count > 1000 || !InImage(members, 0x28ull * count)) continue;
                for (uint32_t i = 0; i < count; ++i) {
                    const auto* m = reinterpret_cast<const uint8_t*>(members) + 0x28ull * i;
                    std::string_view n;
                    if (Text(Rd<uint64_t>(m, 0), Rd<uint64_t>(m, 8), n) && n == member) return int64_t(Rd<uint64_t>(m, 0x10));
                }
            }
        }
        return -1;
    }
    uint64_t fieldResult_ = 0;
    uint64_t FieldResult() const { return fieldResult_; }
    bool FieldOffset(const char* type, const char* path, std::string& why)
    {
        const uint8_t* desc = TypeDesc(type);
        if (!desc) { why = std::string("type ") + type + " not in the game"; return false; }
        uint64_t total = 0;
        for (const char* f = path; *f;) {
            const char* dot = strchr(f, '.');
            std::string_view part(f, dot ? size_t(dot - f) : strlen(f));
            uint64_t off = 0;
            const uint8_t* next = nullptr;
            if (!desc || !Member(desc, part, off, next)) { why = "field " + std::string(part) + " not in the game"; return false; }
            total += off;
            desc = next;
            f = dot ? dot + 1 : f + part.size();
        }
        fieldResult_ = total;
        return true;
    }

    Source src_;
    const char* mod_;
    std::vector<Value> values_;
    std::vector<Feature> features_;
    std::unordered_map<std::string_view, const uint8_t*> types_;
    bool indexed_ = false;
};

// Plain pattern scan ("48 8B ?? 05", "?" also a wildcard) over the image's executable sections: the unique match.
inline uint8_t* ScanUnique(uint8_t* base, const char* pattern)
{
    std::vector<int> pat;
    for (const char* p = pattern; *p;) {
        while (*p == ' ') ++p;
        if (!*p) break;
        if (*p == '?') { pat.push_back(-1); while (*p == '?') ++p; continue; }
        pat.push_back(int(strtoul(p, nullptr, 16)));
        while (*p && *p != ' ') ++p;
    }
    if (pat.empty()) return nullptr;
    size_t lead = 0;
    while (lead < pat.size() && pat[lead] < 0) ++lead;
    if (lead == pat.size()) return nullptr;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    uint8_t* hit = nullptr;
    for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++sec) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        uint8_t* p = base + sec->VirtualAddress;
        const size_t n = (std::min)(size_t(sec->Misc.VirtualSize), size_t(sec->SizeOfRawData));
        if (n < pat.size()) continue;
        uint8_t* end = p + n - pat.size() + 1;
        for (uint8_t* q = p + lead; q < end + lead;) {
            q = static_cast<uint8_t*>(memchr(q, pat[lead], size_t(end + lead - q)));
            if (!q) break;
            uint8_t* c = q - lead;
            size_t i = 0;
            while (i < pat.size() && (pat[i] < 0 || c[i] == pat[i])) ++i;
            if (i == pat.size()) {
                if (hit) return nullptr; // not unique
                hit = c;
            }
            ++q;
        }
    }
    return hit;
}

// In the game: a Source over the running exe that scans through the Greeneye Loader (code as it was before any
// hooks, also behind other mods' hooks). Host = GreeneyeHost; log = the mod's own log line writer.
template <class Host> Source GameSource(const Host* host, void (*log)(const char*))
{
    static const Host* h = nullptr;
    h = host;
    Source s;
    s.base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(s.base + reinterpret_cast<IMAGE_DOS_HEADER*>(s.base)->e_lfanew);
    s.size = nt->OptionalHeader.SizeOfImage;
    s.find = [](const char* pattern) { return h->find(pattern, nullptr); };
    s.read = [](const void* p, void* out, size_t n) { h->read(p, out, n); };
    s.log = log;
    return s;
}

} // namespace layout

#endif // GREENEYE_LAYOUT_H
