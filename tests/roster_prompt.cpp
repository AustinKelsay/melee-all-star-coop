#include "roster_prompt.hpp"
#include <cassert>
using namespace campaign;
using namespace local_play;
int main() {
    Setup draft;
    draft.draft={7,Difficulty::easy,33811};
    assert(rules_preview(draft)=="2 Hearts    /    Unlimited continues");
    draft.draft.length=13;
    draft.draft.difficulty=Difficulty::hard;
    assert(rules_preview(draft)=="3 Hearts    /    1 continue");
    draft.draft.length=25;
    draft.draft.difficulty=Difficulty::very_hard;
    assert(rules_preview(draft)=="5 Hearts    /    No continues");
    draft.draft={7,Difficulty::easy,33811};
    draft.draft.finale=Finale::boss;
    draft.fight=7;
    const auto bosses=rules_preview(draft);
    assert(bosses.find("Peach   x2 + Marth   x2")!=std::string::npos);
    assert(bosses.find("Final Destination")!=std::string::npos);
    draft.fight=1;
    assert(rules_preview(draft)!=bosses);
    assert(rules_preview(draft)==matchup_preview(Run::single_fight(draft.draft,1).upcoming()));
    View v;
    auto prompt=[&](bool solo=false) {return RosterPrompt(v,solo);};
    assert(prompt().start.empty() && prompt().key[0]=="F" && prompt().key[1]=="J");
    v.panel.placed[0]=true;
    assert(prompt().start.empty() && prompt().key[0]=="G");
    assert(prompt(true).start=="P" && prompt(true).key[1]=="Y");
    v.inputs[1].pad=true;
    v.panel.placed[1]=true;
    assert(prompt().start=="START" && prompt().key[1]=="B");
    v.reconnect[1]=true;
    assert(prompt().start.empty() && prompt().action[1]=="Rejoin");
    v.reconnect[1]=false;
    v.panel.opted[0]=true;
    assert(prompt().sweep.find("P2   X")!=std::string::npos);
    v.seat=1;
    assert(prompt().key[0].empty() && prompt().start=="START");
    v.inputs[1].pad=false;
    assert(prompt().key[1]=="G" && prompt().sweep.find("P2   H")!=std::string::npos);
    v.panel.locked[1]=true;
    assert(prompt().start.empty() && prompt().key[1].empty() && prompt().sweep.find("H ")==std::string::npos);
    v.single=true;
    assert(prompt().sweep.empty());
}
