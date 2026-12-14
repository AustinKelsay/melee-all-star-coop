#ifdef NDEBUG
#undef NDEBUG
#endif
#include "rules.hpp"
#include <cassert>
#include <iostream>
using namespace campaign;

static void reset_scene() {
    std::vector<uint8_t> block(0x138,0xff);
    reset_rules(block);
    for (unsigned i=0;i<4;++i) {
        const unsigned p=0x60+0x24*i;
        assert(block[p+11]==0 && block[p+12]==0xdf);
        for (unsigned j:{24,28,32})
            assert(block[p+j]==0x3f && block[p+j+1]==0x80 && !block[p+j+2] && !block[p+j+3]);
    }
    assert(block[11]==0xff && block[0x23]==0xf8 && block[0x27]==0xf);
}

static uint64_t word(const std::vector<uint8_t>& bytes,unsigned offset,unsigned size=4) {
    uint64_t result=0;
    for (unsigned i=0;i<size;++i) result=(result<<8)|bytes.at(offset+i);
    return result;
}

static void modifiers() {
    unsigned themes=0;
    for (auto type:{Twist::giant,Twist::metal,Twist::tiny_swarm,Twist::item_scramble})
    for (unsigned seed=0;seed<24;++seed) {
        Classic cfg{7,Difficulty::easy,seed};
        cfg.ai=AIStyle::pro_plus;
        cfg.items=Items::scrambles;
        cfg.special=SpecialFreq::occasional;
        cfg.twist_mask=twist_bit(type);
        Run plan(cfg);
        unsigned n=1;
        while (plan.itinerary().at(n-1).twist==Twist::none) ++n;
        auto run=Run::single_fight(cfg,n);
        const auto& f=run.upcoming();
        assert(f.twist==type);
        for (auto id:f.opponents) assert(f.stocks(id)==(type==Twist::tiny_swarm?2u:1u));
        for (unsigned reverse:{0,1}) {
            std::vector<uint8_t> block(0x138,0x95);
            block[0xa8]=f.opponents[reverse];
            block[0xcc]=f.opponents[1-reverse];
            reset_rules(block);
            const auto clean=block;
            apply_rules(run,block);
            for (unsigned i=0;i<4;++i) {
                const unsigned p=0x60+0x24*i;
                const bool giant=i==2+reverse && type==Twist::giant;
                const bool tiny=i>=2 && type==Twist::tiny_swarm;
                assert(block[p+11]==(giant?2:tiny?1:0));
                assert(block[p+12]==(i>=2 && type==Twist::metal ? 0xb5 : 0x95));
                assert(word(block,p+24)==(giant?0x3fc00000:0x3f800000));
                assert(word(block,p+28)==(tiny?0x3f000000:0x3f800000));
                assert(word(block,p+32)==(giant?0x3fe66666:tiny?0x3eb33333:0x3f800000));
            }
            if (type==Twist::item_scramble) {
                constexpr uint64_t masks[]={0,0xfffffffc0000000full,0xfffffff80008004full,0xfffffff880040781ull};
                assert(f.item_theme>=1 && f.item_theme<=3);
                themes |= 1u<<f.item_theme;
                assert(block[11]==3 && word(block,0x20,8)==masks[f.item_theme]);
            } else assert(block[11]==0xff && word(block,0x20,8)==0xfffffff80000000full);
            reset_rules(block); // Sanctuary skips apply_rules entirely.
            assert(block==clean);
            apply_rules(plan,block); // Ordinary opener, Scrambles Only.
            assert(block==clean);
        }
    }
    assert(themes==14);
}

static void mixed_rivals() {
    for (auto style:{AIStyle::dynamic,AIStyle::dynamic_plus}) {
        bool ordinary=false, base=false, plus=false, slow=false, fast=false;
        for (unsigned seed=0;seed<64;++seed) {
            Classic cfg{13,Difficulty::normal,seed,StagePool::variety,style};
            Run run(cfg);
            const Run peer(Classic::parse(cfg.settings()));
            for (unsigned n=1;n<=cfg.length;++n) {
                const auto& f=run.upcoming();
                assert(f.ai==peer.itinerary()[n-1].ai);
                assert(competitive(run)==(f.ai!=AIStyle::vanilla));
                if (n==1) assert(!competitive(run) && !f.pilot_count());
                if (n>=10 || milestone(n)) assert(competitive(run));
                for (auto id:f.opponents) {
                    if (f.pilot(id)) {
                        assert(f.pilot(id)==pilot_for(id,expanded(style)));
                        assert(f.reaction()==22u-(f.level-1)/2);
                        slow |= f.reaction()>18;
                        fast |= f.reaction()==18;
                        base |= pilot_for(id)!=nullptr;
                        plus |= !pilot_for(id);
                    } else if (pilot_for(id) && competitive(run)) ordinary=true;
                }
                run.finish(run.id(),{Player::a,1},{Player::b,1});
                if (n<cfg.length)
                    for (auto player:{Player::a,Player::b})
                        run.confirm(run.id(),run.ballot(),player,Choice::save);
            }
        }
        assert(ordinary && base && slow && fast && plus==expanded(style));
    }
}

int main() {
    mixed_rivals();
    modifiers();
    reset_scene();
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
