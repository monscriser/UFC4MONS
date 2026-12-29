// UFC-89: runtime toggles for upstream shadPS4 stability/correctness backports.
//   BB_BACKPORTS=0  turns off all default-on backports
//   BB_BP<n>=0/1    overrides one fix (wins over BB_BACKPORTS=0)
#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace BbBackport {

enum Id : unsigned {
    CeDeWaits5406,     ///< CE/DE counter waits: ce - de, no CE task to wait for (#5406)
    IbFrameFree5258,   ///< free finished nested indirect buffer coroutine frame (#5258)
    IndexBuffer5358,   ///< null or unmapped index buffers (#5358, #5327)
    SamplerClamp5137,  ///< undefined S# fields clamped to defined values (#5137)
    SubmitWaits5231,   ///< every submit wait covers all stages (#5231)
    ImageRange5240,    ///< FindImageFromRange looks only at the first page (#5240)
    InputBarriers5262, ///< vertex, index and indirect buffers take part in barriers (#5262)
    EarlyZ5264,        ///< EarlyFragmentTests with DEPTH_BEFORE_SHADER (#5264, opt-in)
    Count,
};

struct Entry {
    const char* name;
    const char* env;
    bool default_on;
};

inline constexpr std::array<Entry, Count> kEntries{{
    {"5406", "BB_BP5406", true},
    {"5258", "BB_BP5258", true},
    {"5358", "BB_BP5358", true},
    {"5137", "BB_BP5137", true},
    {"5231", "BB_BP5231", true},
    {"5240", "BB_BP5240", true},
    {"5262", "BB_BP5262", true},
    {"5264", "BB_BP5264", false},
}};

namespace Detail {
inline bool Read(const char* env, bool fallback) {
    const char* v = std::getenv(env);
    if (!v || !v[0]) {
        return fallback;
    }
    return !(v[0] == '0' || std::strcmp(v, "off") == 0 || std::strcmp(v, "false") == 0);
}

inline const std::array<bool, Count>& States() {
    static const std::array<bool, Count> states = [] {
        const bool all = Read("BB_BACKPORTS", true);
        std::array<bool, Count> s{};
        for (unsigned i = 0; i < Count; ++i) {
            s[i] = Read(kEntries[i].env, all && kEntries[i].default_on);
        }
        return s;
    }();
    return states;
}
} // namespace Detail

inline bool On(Id id) {
    return Detail::States()[id];
}

inline void LogOnce() {
    static const bool logged = [] {
        char line[256];
        int n = std::snprintf(line, sizeof(line), "Backports:");
        for (unsigned i = 0; i < Count && n > 0 && n < int(sizeof(line)); ++i) {
            n += std::snprintf(line + n, sizeof(line) - n, " %s=%s", kEntries[i].name,
                               Detail::States()[i] ? "on" : "off");
        }
        std::printf("%s (BB_BACKPORTS=0: all off; BB_BP<n>=0/1 per fix)\n", line);
        std::fflush(stdout);
        return true;
    }();
    (void)logged;
}

} // namespace BbBackport
