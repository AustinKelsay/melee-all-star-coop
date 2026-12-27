#include "setup.hpp"
#include <cassert>
using namespace campaign;

struct Editor {
    Setup menu;
    Panel panel;
    Classic current{7,Difficulty::easy,33811};
    bool solo=true, review=false;
    unsigned selected=0;
    Action input(Buttons b) { return menu.update(b,panel,current,solo,selected,review); }
    Action tap(bool Buttons::*key) {
        input({});
        Buttons b{};
        b.*key=true;
        return input(b);
    }
    void focus(unsigned page,unsigned field) {
        while (menu.page!=page) tap(&Buttons::next_color);
        for (unsigned i=0;i<=menu.layout(solo).count && menu.row!=field;++i) tap(&Buttons::down);
        assert(menu.row==field);
    }
};

int main() {
    {
        Editor e;
        e.current.solo_format=SoloFormat::one_v_one;
        e.tap(&Buttons::settings);
        e.focus(1,Setup::level_row);
        e.tap(&Buttons::right);
        assert(e.menu.draft.solo_format==SoloFormat::outnumbered);
        e.focus(0,Setup::partner_mode_row);
        e.tap(&Buttons::right);
        assert(!e.menu.draft.true_solo() && !e.menu.pro_partner);
        e.tap(&Buttons::left);
        assert(e.menu.planned_run().true_solo());
    }
    using S=Setup;
    {
        Editor e;
        e.tap(&Buttons::settings);
        e.focus(1,S::boss_mode_row);
        e.tap(&Buttons::left);
        e.focus(1,S::pro_speed_row);
        e.tap(&Buttons::right);
        assert(e.menu.draft.boss_mode==BossMode::all && e.menu.draft.pro_speed==ProSpeed::chill);
        assert(e.tap(&Buttons::confirm)==Action::apply);
    }
    {
        Editor e;
        e.review=true;
        e.selected=5;
        assert(e.tap(&Buttons::settings)==Action::editing);
        assert(e.menu.fight==5 && e.menu.planned_run().single());
        e.focus(1,S::fight_row);
        e.tap(&Buttons::right);
        assert(e.menu.fight==5 && e.tap(&Buttons::confirm)==Action::cancel);
    }
    for (unsigned models:{0,1,2}) {
        Editor e;
        auto& m=e.menu;
        m.models=models;
        e.current=Classic::parse("25-hard-112-curated-progressive-classic-themed-off-encore-classic-mixed:5");
        assert(e.tap(&Buttons::settings)==Action::editing && m.row==S::preset_row);
        assert(m.customized() && m.planned_run().classic()->settings()==e.current.settings());
        assert(e.tap(&Buttons::confirm)==Action::apply && m.draft.settings()==e.current.settings());
        e.tap(&Buttons::settings);
        e.focus(1,S::partner_row);
        e.tap(&Buttons::left);
        e.tap(&Buttons::down);
        e.tap(&Buttons::right);
        e.focus(0,S::preset_row);
        for (unsigned tab:{1,2,3,4,0}) {
            e.tap(&Buttons::right);
            assert(unsigned(m.preset)==tab && !m.customized());
            assert(m.draft.length==25 && m.draft.seed==112 && m.draft.difficulty==Difficulty::hard);
            assert(m.partner==19 && m.level==8 && e.panel.fighter[1]==20);
            assert(m.draft.ai==(!models?AIStyle::competitive:models==2?AIStyle::dynamic_plus:AIStyle::dynamic));
            const std::string ai=!models?"competitive":models==2?"dynamic+":"dynamic";
            const std::string expected[]={
                "variety-"+ai+"-scrambles-captains-classic-boss-classic-mixed"+(models?":7f":":6f"),
                "competitive-"+ai+"-off-shuffle-doubles-elite",
                "curated-"+ai+"-curated-captains-teamwork-encore-adventure",
                "curated-"+ai+"-curated-captains-classic-boss-roguelike",
                "competitive-"+ai+"-off-captains-classic-boss-bossrush-off-std-all-standard"};
            assert(m.draft.settings()=="25-hard-112-"+expected[tab]);
        }
        e.focus(0,S::stages_row);
        e.tap(&Buttons::right);
        assert(m.draft.stages==StagePool::chaos && !m.eligible(S::enrage_row));
        assert(m.enabled()==6 && m.planned_run().upcoming().pilot_count()==0);
        e.tap(&Buttons::left);
        assert(m.draft.stages==StagePool::variety);
        e.focus(0,S::cpu_row);
        e.tap(&Buttons::right);
        assert(m.draft.ai==(!models?AIStyle::vanilla:models==2?AIStyle::pro_plus:AIStyle::pro));
        e.tap(&Buttons::right);
        e.tap(&Buttons::right);
        e.tap(&Buttons::right);
        assert(m.draft.ai==(!models?AIStyle::competitive:models==2?AIStyle::adaptive_plus:AIStyle::adaptive));
        e.focus(0,S::encounters_row);
        e.tap(&Buttons::right);
        assert(m.page==2 && m.layout(true).count==7 && m.enabled()==(models?7u:6u));
        for (unsigned i=S::giant_row;i<=S::hyper_row;++i) {
            assert(m.row==i);
            const auto mask=m.draft.twist_mask;
            e.tap(&Buttons::left);
            assert(m.draft.twist_mask==(mask^(m.eligible(i)?S::bit(i):0)));
            e.tap(&Buttons::right);
            assert(m.draft.twist_mask==mask);
            e.tap(&Buttons::down);
        }
        e.focus(0,S::items_row);
        e.tap(&Buttons::left);
        e.focus(2,S::scramble_row);
        const auto mask=m.draft.twist_mask;
        e.tap(&Buttons::left);
        assert(!m.eligible(m.row) && m.draft.twist_mask==mask);
        assert(e.tap(&Buttons::back)==Action::cancel);
        assert(e.panel.fighter[1]==20 && m.saved_level==7);
    }
    for (bool solo:{false,true}) {
        Editor e;
        e.solo=solo;
        e.panel.placed[0]=true;
        e.panel.opted={true,true};
        auto& m=e.menu;
        e.tap(&Buttons::settings);
        const auto first=m.layout(solo);
        assert(first.count==(solo?9u:8u));
        assert(first.fields[1]==S::difficulty_row);
        assert(first.fields[2]==(solo?S::partner_mode_row:S::cpu_row));
        e.focus(1,S::mode_row);
        assert(m.layout(solo).count==(solo?9u:7u));
        e.tap(&Buttons::left);
        assert(!m.fight && !m.edits);
        e.tap(&Buttons::right);
        e.tap(&Buttons::right);
        assert(m.fight==1 && m.edits==1);
        e.tap(&Buttons::down);
        e.tap(&Buttons::left);
        assert(m.fight==7 && m.planned_run().upcoming().stage==32);
        assert(e.tap(&Buttons::back)==Action::cancel && e.panel.challenge());
        e.tap(&Buttons::settings);
        e.focus(0,S::length_row);
        e.tap(&Buttons::right);
        e.focus(1,S::mode_row);
        e.tap(&Buttons::right);
        e.tap(&Buttons::down);
        e.tap(&Buttons::left);
        assert(m.fight==13);
        e.focus(0,S::length_row);
        e.tap(&Buttons::left);
        assert(m.fight==7 && m.draft.length==7);
        assert(e.tap(&Buttons::settings)==Action::apply && !e.panel.challenge() && e.panel.placed[0]);
        e.selected=7;
        e.tap(&Buttons::settings);
        e.tap(&Buttons::left);
        assert(m.draft.mode==Mode::bossrush && !m.fight);
        e.focus(1,S::mode_row);
        e.tap(&Buttons::right);
        assert(!m.fight && !m.planned_run().single());
        m.fight=3;
        assert(!m.planned_run().single());
    }
    for (unsigned models:{0,1,2}) {
        Editor e;
        auto& m=e.menu;
        m.models=models;
        e.tap(&Buttons::settings);
        e.focus(1,S::level_row);
        for (int i=0;i<3;++i) e.tap(&Buttons::right);
        assert(m.pro_partner==bool(models));
        if (!models) { assert(m.level==1); continue; }
        e.tap(&Buttons::up);
        for (unsigned fighter:{19,17,9,7,2,0,20}) {
            if (!pilot_for(fighter,m.plus())) continue;
            e.tap(&Buttons::left);
            assert(m.partner==fighter && m.pro_partner);
        }
        e.tap(&Buttons::left);
        assert(e.tap(&Buttons::confirm)==Action::apply && m.saved_pro && e.panel.fighter[1]==m.partner);
        Buttons hold{};
        hold.confirm=true;
        assert(e.input(hold)==Action::consumed && e.input({})==Action::pass);
        e.tap(&Buttons::settings);
        e.focus(1,S::level_row);
        e.tap(&Buttons::left);
        assert(!m.pro_partner && m.level==9);
        assert(e.tap(&Buttons::back)==Action::cancel && m.saved_pro);
        e.tap(&Buttons::settings);
        e.focus(1,S::level_row);
        e.tap(&Buttons::right);
        assert(!m.pro_partner && m.level==1);
        e.tap(&Buttons::confirm);
        assert(!m.saved_pro && m.saved_level==1);
    }
    // The launcher's tab and inactive type preferences are independent of the
    // compact Classic spec. Cancel must preserve both, including a zero mask.
    Editor custom;
    custom.menu.applied=S::Preset::doubles;
    custom.menu.dormant_mask=0;
    custom.tap(&Buttons::settings);
    assert(custom.menu.preset==S::Preset::doubles && custom.menu.enabled()==0);
    custom.focus(0,S::special_row);
    custom.tap(&Buttons::right);
    assert(custom.menu.draft.special==SpecialFreq::off);
    custom.tap(&Buttons::back);
    custom.tap(&Buttons::settings);
    assert(custom.menu.preset==S::Preset::doubles && !custom.menu.enabled());
    custom.focus(2,S::metal_row);
    custom.tap(&Buttons::right);
    custom.focus(0,S::special_row);
    custom.tap(&Buttons::right);
    assert(custom.menu.draft.special==SpecialFreq::occasional);
    custom.focus(2,S::metal_row);
    custom.tap(&Buttons::left);
    assert(!custom.menu.enabled() && custom.menu.draft.special==SpecialFreq::off);
    assert(Classic::parse(custom.menu.draft.settings()).special==SpecialFreq::off);
    Editor edits;
    auto& d=edits.menu;
    edits.tap(&Buttons::settings);
    for (auto field:{S::difficulty_row,S::stages_row,S::special_row,S::items_row,S::finale_row}) {
        edits.focus(0,field);
        edits.tap(&Buttons::right);
    }
    assert(d.draft.difficulty==Difficulty::normal && d.draft.stages==StagePool::competitive);
    assert(d.draft.special==SpecialFreq::occasional && d.draft.items==Items::scrambles && d.draft.finale==Finale::encore);
    edits.focus(1,S::lineup_row);
    edits.tap(&Buttons::right);
    assert(d.draft.lineup==Lineup::themed);
    edits.tap(&Buttons::right);
    assert(d.draft.lineup==Lineup::captains && d.planned_run().itinerary()[2].captain);
    edits.tap(&Buttons::down);
    for (auto goals:{Goals::teamwork,Goals::doubles,Goals::off,Goals::classic}) {
        edits.tap(&Buttons::right);
        assert(d.draft.goals==goals);
    }
    for (bool solo:{false,true}) {
        Editor e;
        e.solo=solo;
        auto& m=e.menu;
        e.tap(&Buttons::settings);
        for (unsigned tab=0;tab<5;++tab) {
            e.focus(0,S::preset_row);
            e.tap(&Buttons::right);
            assert(!m.customized() && m.draft.friendly_fire && m.draft.launch==Launch::standard);
            e.focus(1,S::friendly_fire_row);
            e.tap(&Buttons::left);
            assert(m.customized() && !m.planned_run().classic()->friendly_fire);
            e.focus(1,S::launch_row);
            for (auto ratio:{Launch::spicy,Launch::party,Launch::standard}) {
                e.tap(&Buttons::right);
                assert(m.planned_run().classic()->launch==ratio);
            }
            e.tap(&Buttons::left);
            assert(m.draft.launch==Launch::party);
        }
        assert(e.tap(&Buttons::confirm)==Action::apply);
    }
    Editor review;
    review.current.friendly_fire=false;
    review.current.launch=Launch::party;
    review.review=true;
    review.solo=false;
    review.panel.locked[0]=true;
    Buttons held{};
    held.settings=held.confirm=held.right=true;
    assert(review.input(held)==Action::editing);
    held={};
    held.down=true;
    review.input(held);
    assert(review.menu.row==S::preset_row && review.menu.centering);
    for (unsigned page:{0,1,2}) {
        for (unsigned i=0;i<=review.menu.layout(false).count;++i) {
            review.tap(&Buttons::left);
            if (review.menu.page!=page) break;
            review.tap(&Buttons::down);
        }
        if (review.menu.page==page) review.tap(&Buttons::next_color);
        assert(review.menu.draft.settings()==review.current.settings() && !review.menu.edits);
    }
    assert(review.tap(&Buttons::confirm)==Action::cancel);
    held={};
    held.confirm=true;
    assert(review.input(held)==Action::consumed && !review.panel.locked[1]);
    Panel p;
    Setup menu;
    Classic config{7,Difficulty::easy,33811};
    auto input=[&](Buttons b){ return menu.update(b,p,config,true); };
    auto tap=[&](bool Buttons::*key) {
        input({});
        Buttons b{};
        b.*key=true;
        return input(b);
    };
    p.enter(Screen::interrupted);
    held.confirm = true;
    assert(input(held) == Action::pass && input(held) == Action::pass);
    input({});
    assert(!menu.open && tap(&Buttons::confirm) == Action::reselect);
    p.enter(Screen::defeat);
    assert(tap(&Buttons::confirm) == Action::pass);
    assert(tap(&Buttons::back) == Action::reselect);

    // Boss Rush only allows Enrage among special twists in native setup.
    {
        Setup rush;
        rush.models=1;
        rush.preset=Setup::Preset::bossrush;
        rush.draft=rush.defaults();
        assert(rush.draft.mode==Mode::bossrush);
        assert(rush.eligible(Setup::enrage_row));
        for (unsigned row : {Setup::giant_row,Setup::metal_row,Setup::tiny_row,
                             Setup::scramble_row,Setup::blitz_row,Setup::hyper_row})
            assert(!rush.eligible(row));
        assert(rush.enabled()==1);
    }

    // On the couch, first B withdraws readiness. A held B cannot quit.
    for (auto screen : {Screen::victory,Screen::defeat}) {
        Panel team;
        Setup local;
        team.enter(screen);
        auto step=[&](Buttons first) {
            auto action=local.update(first,team,config,false);
            if (action==Action::pass) team.update({first,Buttons{}});
            return action;
        };
        Buttons a{},b{};
        a.confirm=b.back=true;
        step(a);
        assert(!team.locked[0]);
        step({});
        step(a);
        assert(team.locked[0] && !team.both());
        assert(step(b)==Action::pass && !team.locked[0]);
        assert(step(b)==Action::pass);
        step({});
        assert(step(b)==Action::reselect);
    }
}
