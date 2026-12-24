#include "src/public_render_policy.h"
#include <cassert>
#include <stdexcept>

int main() {
    bool called = false;
    const auto disabled = myxmr::display_pow_hash(false, [&]() -> std::string {
        called = true;
        throw std::runtime_error("Public rendering must not calculate a mining hash");
    });
    assert(!called && disabled == "Not calculated by the public explorer");
    const auto enabled = myxmr::display_pow_hash(true, [&]() {
        called = true;
        return std::string("explicit diagnostic result");
    });
    assert(called && enabled == "explicit diagnostic result");
}
