#pragma once

#include "run.hpp"

namespace campaign {

// One controller style covers all ordinary CPUs. Model seats supply their own pads.
inline bool competitive(const Run& run) {
    if (!run.classic()) return true;
    const auto style = run.classic()->ai;
    return trained(style) || style == AIStyle::competitive ||
           (style == AIStyle::progressive && run.number() > run.size() / 2);
}

// The patched host calls this after filling the default item bytes and before
// hashing the block. Keep the original block byte-for-byte when items are off.
inline void apply_rules(const Run& run, std::vector<uint8_t>& block) {
    if (!run.classic() || run.classic()->items == Items::off) return;
    // Native Item Switch starts with every bit on and clears disabled item
    // kinds (gm_1601.c, fn_801640B0). Preserve the four container bits and
    // reserved upper bits. The six choices below use ItemKind from it/forward.h.
    constexpr uint64_t curated_mask = 0xfffffff80000000full |
        (1ull << 7)  | (1ull << 13) | (1ull << 14) | // Mr. Saturn, Parasol, Green Shell
        (1ull << 17) | (1ull << 20) | (1ull << 31);  // Freezie, Flipper, Bunny Hood
    const bool curated = run.classic()->items == Items::curated;
    const uint64_t mask = curated ? curated_mask : ~uint64_t{0};
    block.at(0x0b) = curated ? 1 : 2; // Low or Medium
    for (unsigned i = 0; i < 8; ++i)
        block.at(0x20 + i) = static_cast<uint8_t>(mask >> (56 - 8 * i));
}

} // namespace campaign
