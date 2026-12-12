#ifdef NDEBUG
#undef NDEBUG
#endif
#include "rules.hpp"
#include <cassert>
#include <iostream>
using namespace campaign;

int main() {
    // Applying the campaign defaults must leave the host's entire block alone.
    std::vector<uint8_t> initial(0x138, 0x5a);
    initial[0x0b] = 0xff;
    auto block = initial;
    Run standard({13, Difficulty::normal, 7});
    assert(competitive(standard));
    apply_rules(standard, block);
    assert(block == initial);

    Classic options{7, Difficulty::easy, 13};
    options.ai = AIStyle::vanilla;
    options.items = Items::classic;
    Run vanilla(options);
    assert(!competitive(vanilla));
    apply_rules(vanilla, block);
    auto expected = initial;
    expected[0x0b] = 2;
    for (int i = 0x20; i < 0x28; ++i) expected[i] = 0xff;
    assert(block == expected);

    // The item switch is one big-endian 64-bit word, independent of AI.
    options.ai = AIStyle::competitive;
    options.items = Items::curated;
    Run curated(options);
    assert(competitive(curated));
    apply_rules(curated, block);
    expected[0x0b] = 1;
    const uint8_t mask[8] = {0xff, 0xff, 0xff, 0xf8, 0x80, 0x12, 0x60, 0x8f};
    for (int i = 0; i < 8; ++i) expected[0x20 + i] = mask[i];
    assert(block == expected);

    // Retrying a fight increases the attempt count, but does not advance AI.
    for (unsigned length : {7, 13, 25}) {
        options.length = length;
        options.ai = AIStyle::progressive;
        Run run(options);
        for (unsigned fight = 1; fight <= length; ++fight) {
            bool late = fight > length / 2;
            assert(competitive(run) == late);
            run.finish(run.id(), {Player::a, {}}, {Player::b, {}});
            run.resume();
            assert(competitive(run) == late);
            run.finish(run.id(), {Player::a, 1}, {Player::b, 1});
            if (fight < length)
                for (auto player : {Player::a, Player::b})
                    run.confirm(run.id(), run.ballot(), player, Choice::save);
        }
        run.restart();
        assert(!competitive(run));
    }
    std::cout << "Classic engine rules passed\n";
}
