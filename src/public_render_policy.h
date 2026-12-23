#pragma once
#include <string>
#include <utility>

namespace myxmr {
// Blocks in the explorer come from the node's validated database. Calculating
// a mining hash is an optional diagnostic, not part of rendering a public page.
template<class Compute>
std::string display_pow_hash(bool enabled, Compute&& compute) {
    if (!enabled) return "Not calculated by the public explorer";
    return std::forward<Compute>(compute)();
}
}
