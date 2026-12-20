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

static void match_switches() {
    Classic cfg{7,Difficulty::normal,42};
    std::vector<uint8_t> block(0x138,0xa4);
    for (bool friendly:{false,true}) for (auto launch:{Launch::party,Launch::spicy,Launch::standard}) {
        cfg.friendly_fire=friendly;
        cfg.launch=launch;
        block[1]=friendly?0xa4:0xa5;
        apply_rules(Run(cfg),block);
        assert(block[1]==(friendly?0xa5:0xa4));
        assert(word(block,0x30)==(launch==Launch::party?0x3fc00000:launch==Launch::spicy?0x3fa00000:0x3f800000));
        assert(word(block,0x2c)==0xa4a4a4a4 && word(block,0x34)==0xa4a4a4a4);
        const auto applied=block;
        apply_rules(Run(cfg),block);
        assert(block==applied);
        reset_rules(block);
        assert(block[1]==0xa5 && word(block,0x30)==0x3f800000);
    }
}

static void modifiers() {
    unsigned themes=0;
    for (auto type:{Twist::giant,Twist::metal,Twist::tiny_swarm,Twist::item_scramble,Twist::blitz,Twist::hyper})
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
        for (auto id:f.enemies()) assert(f.stocks(id)==(type==Twist::tiny_swarm?2u:1u));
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
                assert(word(block,p+24)==(giant?0x3fc00000:type==Twist::hyper?0x3faccccd:0x3f800000));
                assert(word(block,p+28)==(tiny?0x3f000000:type==Twist::hyper?0x3f4ccccd:0x3f800000));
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
            for (auto mode:{Mode::adventure,Mode::roguelike}) {
                auto branch=cfg;
                branch.mode=mode;
                const Run route(branch);
                const auto& captain=route.journey().alternative[3];
                assert(captain.captain && captain.ai==style);
            }
            Run run(cfg);
            const Run peer(Classic::parse(cfg.settings()));
            for (unsigned n=1;n<=cfg.length;++n) {
                const auto& f=run.upcoming();
                assert(f.ai==peer.itinerary()[n-1].ai);
                assert(competitive(run)==(f.ai!=AIStyle::vanilla));
                if (n==1) assert(!competitive(run) && !f.pilot_count());
                if (n>=10 || milestone(n)) assert(competitive(run));
                for (auto id:f.enemies()) {
                    if (f.pilot(id)) {
                        assert(f.pilot(id)==pilot_for(id,expanded(style)));
                        assert(f.reaction(id)==(id==0 ? 25u : 22u)-(f.level-1)/2);
                        slow |= f.reaction(id)>policy_delay(id);
                        fast |= f.reaction(id)==policy_delay(id);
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

static void power_readout() {
    Inventory bag;
    auto summary=[&](Twist twist=Twist::none) {
        const auto tc=team_combat(bag,2,{20,0},twist);
        const auto text=team_combat_summary(tc);
        assert(team_combat_modified(tc)==!text.empty());
        return text;
    };
    assert(summary().empty() && summary(Twist::blitz).empty());
    assert(summary(Twist::hyper)=="1.35x ATK   /   0.80x DEF");
    bag.next_tonic=Tonic::metal;
    assert(summary()=="METAL");
    bag.next_tonic=Tonic::giant;
    assert(summary()=="1.20x ATK   /   GIANT");
    bag.next_tonic=Tonic::none;
    bag.owned=1u<<unsigned(Good::spark);
    assert(summary()=="1.15x ATK");
    bag.owned=1u<<unsigned(Good::titan);
    assert(summary()=="1.25x DEF");
    bag.owned=1u<<unsigned(Good::berserk);
    assert(summary().empty());
    bag.owned|=1u<<unsigned(Good::wind);
    assert(summary().empty() && summary(Twist::blitz)=="1.25x ATK   /   1.15x DEF");
}

static void team_builds() {
    {
        Inventory gear;
        auto add=[&](Good item) { gear.owned|=1u<<unsigned(item); };
        add(Good::momentum);
        assert(team_combat(gear,2,{49,49}).attack==1.10f);
        assert(team_combat(gear,2,{0,50}).attack==1.f);
        add(Good::spark);
        assert(gear.overdrive() && team_combat(gear,2,{0,0}).attack==1.15f*1.10f*1.15f);
        add(Good::blood_oath);
        assert(team_opening(gear,Twist::blitz,5)==90);
        assert(campaign_finish(Twist::blitz,Player::a,90,gear).damage==5);
        assert(campaign_finish(Twist::none,Player::a,20,gear).damage==0);
        assert(!campaign_finish(Twist::none,Player::b,{},gear).damage);
        assert(team_combat(gear,2,{25,0}).attack==1.15f*1.35f);
        add(Good::leech);
        assert(gear.crimson_pact() && team_opening(gear,Twist::none,5)==15);
        assert(team_combat(gear,2,{25,0}).momentum);
        gear={};
        add(Good::anchor);
        assert(team_combat(gear,0,{}).defense==1.20f);
        add(Good::titan);
        assert(gear.unbreakable() && team_combat(gear,1,{}).defense==1.25f*1.20f*1.15f);
        assert(team_combat(gear,1,{}).attack==1.10f && team_combat(gear,2,{}).defense==1.25f);
        for (auto partner:{Good::crest,Good::charm}) {
            gear={};
            add(Good::fragile_crown);
            assert(team_combat(gear,2,{}).defense==.80f && gear.win_income(2,false,0)==3);
            add(partner);
            assert(gear.high_roller() && team_combat(gear,2,{}).defense==.90f);
            gear.coins=3;
            assert(team_combat(gear,2,{}).attack==1.20f);
            gear.coins=4;
            assert(team_combat(gear,2,{}).attack==1.20f*1.15f);
        }
        gear={};
        add(Good::soul_tax);
        assert(team_combat(gear,2,{}).defense==1.25f && gear.reroll_cost()==2);
        assert(!gear.win_income(2,false,0) && !gear.win_income(7,false,0,true,true));
        add(Good::scavenger);
        assert(gear.win_income(2,false,0,true)==2 && gear.win_income(7,false,0,true,true)==1);
        add(Good::greed_pact);
        add(Good::crest);
        assert(gear.reroll_cost()==1 && gear.shop_price(5)==3 && gear.shop_price(2)==1);
    }
    Inventory bag;
    auto equip=[&](Good item) { bag.owned|=1u<<unsigned(item); };
    equip(Good::glass);
    auto stats=team_combat(bag,2,{80,80});
    assert(stats.attack==1.30f && stats.defense==.87f && !stats.clutch);
    assert(team_combat_summary(stats)=="1.30x ATK   /   0.87x DEF");
    equip(Good::titan);
    stats=team_combat(bag,2,{0,0});
    assert(bag.juggernaut() && stats.attack==1.30f*1.10f && stats.defense==1.25f);
    assert(team_combat_summary(stats)=="1.43x ATK   /   1.25x DEF");
    equip(Good::berserk);
    assert(!bag.last_stand());
    assert(!team_combat(bag,2,{19,19},Twist::blitz).clutch);
    assert(team_combat(bag,2,{20,0},Twist::blitz).clutch);
    assert(team_combat(bag,2,{0,20},Twist::blitz).clutch);
    assert(opening_damage(Twist::blitz,12)==72);
    assert(campaign_finish(Twist::blitz,Player::a,72).damage==12);
    assert(campaign_finish(Twist::blitz,Player::b,40).damage==0);
    assert(!campaign_finish(Twist::blitz,Player::b,{}).damage);
    assert(campaign_finish(Twist::hyper,Player::a,72).damage==72);
    assert(!team_combat(bag,2,{79,79}).clutch);
    for (unsigned hp:{0,1,2}) for (unsigned a:{79,80}) for (unsigned b:{79,80}) {
        const auto tc=team_combat(bag,hp,{a,b});
        const bool active=hp<=1 || a>=80 || b>=80;
        assert(tc.clutch==active && tc.defense==1.25f);
        assert(tc.attack==1.30f*1.10f*(active?1.25f:1.f));
    }
    equip(Good::spark);
    const auto base=bag;
    for (auto partner:{Good::wind,Good::bell}) {
        bag=base;
        equip(partner);
        bag.next_tonic=Tonic::giant;
        assert(bag.last_stand() && team_combat(bag,2,{79,79}).defense==1.25f);
        const auto tc=team_combat(bag,2,{0,80});
        assert(tc.attack==1.15f*1.30f*1.10f*1.25f*1.20f && tc.defense==1.25f*1.15f);
        assert(tc.size==2 && tc.scale==1.45f && !tc.metal);
        assert(team_combat_summary(tc)=="2.47x ATK   /   1.44x DEF   /   GIANT");
        const auto hyper=team_combat(bag,2,{0,80},Twist::hyper);
        assert(hyper.attack==tc.attack*1.35f && hyper.defense==tc.defense*.80f);
        assert(team_combat_summary(hyper)=="3.33x ATK   /   1.15x DEF   /   GIANT");
        assert(hyper.size==tc.size && hyper.scale==tc.scale);
    }
}

// Buy each item at a real opening shop, then inspect the console bytes.
static void combat_ports() {
    for (auto item:{Good::spark,Good::glass,Good::titan,Good::berserk,Good::giant_brew,Good::metal_brew}) {
        bool checked=false;
        for (unsigned seed=0;seed<500 && !checked;++seed) {
            Classic cfg{7,Difficulty::easy,seed};
            cfg.mode=Mode::roguelike;
            cfg.launch=Launch::spicy;
            cfg.friendly_fire=false;
            cfg.goals=Goals::doubles;
            Run r(cfg);
            const auto& stock=r.journey().markets[1].shop;
            const unsigned pick=stock[0].item==item ? 0 : 1;
            if (stock[pick].item!=item) continue;
            r.finish(r.id(),{Player::a,0},{Player::b,80},600,Credit{3,{1,1},2,120});
            for (auto p:{Player::a,Player::b}) r.choose(r.id(),r.ballot(),p,0);
            if (!r.can_choose(pick)) continue;
            for (auto p:{Player::a,Player::b}) r.choose(r.id(),r.ballot(),p,pick);
            std::vector<uint8_t> block(0x138,0x95);
            reset_rules(block);
            const auto clean=block;
            apply_rules(r,block);
            assert(block==clean && r.phase()==Phase::rest);
            for (auto p:{Player::a,Player::b}) r.confirm(r.id(),r.ballot(),p,Choice::save);
            apply_rules(r,block);
            assert(!(block[1]&1) && word(block,0x30)==0x3fa00000);
            const bool giant=item==Good::giant_brew;
            const auto atk=item==Good::spark ? 0x3f933333 : item==Good::glass ? 0x3fa66666 :
                           item==Good::berserk ? 0x3fa00000 : giant ? 0x3f99999a : 0x3f800000;
            const auto def=item==Good::titan ? 0x3fa00000 : item==Good::glass ? 0x3f5eb852 : 0x3f800000;
            for (unsigned base:{0x60,0x84}) {
                assert(block[base+11]==(giant?2:0));
                assert(block[base+12]==(item==Good::metal_brew?0xb5:0x95));
                assert(word(block,base+24)==unsigned(atk) && word(block,base+28)==unsigned(def));
                assert(word(block,base+32)==(giant?0x3fb9999a:0x3f800000));
            }
            assert(std::equal(block.begin()+0xa8,block.end(),clean.begin()+0xa8));
            reset_rules(block);
            assert(block==clean);
            checked=true;
        }
        assert(checked);
    }
}

static void opening_relics() {
    Inventory bag;
    auto equip=[&](Good item) { bag.owned|=1u<<unsigned(item); };
    equip(Good::aegis);
    equip(Good::leech);
    equip(Good::bounty);
    bag.coins=4;
    assert(!bag.golden_age() && !bag.blood_rush());
    assert(team_combat(bag,1,{79,79}).attack==1.f);
    assert(team_combat(bag,1,{79,79}).defense==1.18f);
    equip(Good::berserk);
    equip(Good::purse);
    assert(bag.golden_age() && bag.blood_rush());
    for (unsigned coins:{3,4,5}) {
        bag.coins=coins;
        const auto golden=coins>=4 ? 1.10f : 1.f;
        const auto safe=team_combat(bag,2,{19,19},Twist::blitz);
        assert(!safe.clutch && safe.attack==golden && safe.defense==1.18f);
        for (auto a:{0u,20u}) {
            const auto tc=team_combat(bag,2,{a,20-a},Twist::blitz);
            assert(tc.clutch && tc.defense==1.f && tc.attack==1.25f*1.15f*golden);
        }
        const auto low=team_combat(bag,1,{79,79});
        assert(low.clutch && low.defense==1.18f && low.attack==1.25f*1.15f*golden);
    }
}

int main() {
    {
        Inventory bag;
        for (auto item:{Good::aegis,Good::berserk,Good::momentum}) bag.owned|=1u<<unsigned(item);
        auto tc=team_combat(bag,2,{49,120},Twist::none,true);
        assert(tc.shield && tc.momentum && !tc.clutch);
        tc=team_combat(bag,2,{80,0},Twist::none,true);
        assert(!tc.shield && !tc.momentum && tc.clutch);
        Classic c{13,Difficulty::normal,1};
        c.solo_format=SoloFormat::outnumbered;
        for (auto n:{1,5,10}) for (auto twist:{Twist::giant,Twist::metal,Twist::tiny_swarm,Twist::hyper}) {
            Run r=Run::single_fight(c,n);
            auto& f=const_cast<Encounter&>(r.upcoming());
            f.twist=twist;
            std::vector<uint8_t> block(0x138);
            reset_rules(block);
            apply_rules(r,block);
            for (unsigned p=1;p<=3;++p) {
                unsigned b=0x60+p*0x24;
                bool changed=block[b+11] || block[b+12] || word(block,b+24)!=0x3f800000;
                assert(changed==f.enemy_port(p));
            }
        }
    }
    Encounter pro{31,"Speed",{0,2}};
    for (auto speed:{ProSpeed::standard,ProSpeed::chill,ProSpeed::fast}) {
        pro.pro_speed=speed;
        pro.ai=AIStyle::adaptive_plus;
        const unsigned floor=speed==ProSpeed::chill ? 22 : 18;
        pro.level=1;
        assert(pro.reaction(2)==floor+(speed==ProSpeed::fast ? 2 : 4));
        for (unsigned level=1;level<=9;++level) {
            pro.level=level;
            assert(pro.reaction(0)==pro.reaction(2)+3 && pro.extra_delay()<=8);
        }
        assert(pro.reaction(2)==floor);
        pro.ai=AIStyle::pro_plus;
        pro.level=1;
        assert(pro.reaction(2)==floor && pro.extra_delay(true)==floor-18);
    }
    opening_relics();
    match_switches();
    power_readout();
    team_builds();
    combat_ports();
    mixed_rivals();
    modifiers();
    reset_scene();
    // Applying the campaign defaults must leave the host's entire block alone.
    std::vector<uint8_t> initial(0x138, 0x5a);
    initial[1] |= 1u;
    initial[0x30]=0x3f;
    initial[0x31]=0x80;
    initial[0x32]=initial[0x33]=0;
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
