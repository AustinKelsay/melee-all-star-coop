#include "result_prompt.hpp"
#include <cassert>
using namespace local_play;
using namespace campaign;

int main() {
    View v;
    v.classic=Classic{7,Difficulty::hard,33811};
    v.panel.enter(Screen::defeat,1);
    v.can_continue=true;
    v.continues=1;
    const ResultPrompt couch(v,false);
    assert(couch.title=="Continue?" && couch.action=="RETRY FIGHT");
    assert(couch.budget=="1 CONTINUE LEFT");
    assert(couch.key[0]=="F" && couch.key[1]=="J" && couch.reselect=="G");
    auto before=v.panel.locked;
    v.panel.locked[0]=true;
    assert(result_sound(before,v.panel,-1)==2);
    ResultPrompt waiting(v,false);
    assert(waiting.reselect.empty() && waiting.key[0]=="G" && waiting.status[0]=="Undo");
    assert(waiting.key[1]=="J");
    assert(result_sound(before,v.panel,1)==0); // guest never hears a remote menu press
    before=v.panel.locked;
    assert(result_sound(before,v.panel,-1)==0);
    v.inputs[0].pad=true;
    assert(ResultPrompt(v,false).key[0]=="B");
    v.inputs[0].pad=false;
    v.seat=1;
    ResultPrompt guest(v,false);
    assert(guest.key[0].empty() && guest.status[0]=="Ready" && guest.key[1]=="F");
    assert(guest.reselect.empty());
    v.panel.locked[0]=false;
    assert(result_sound(before,v.panel,-1)==3);
    v.panel.locked[1]=true;
    assert(ResultPrompt(v,false).key[1].empty());
    v.panel.locked={};
    v.inputs[1].pad=true;
    assert(ResultPrompt(v,false).key[1]=="A");
    v.seat=-1;
    v.inputs[0].pad=true;
    v.continues=2;
    assert(ResultPrompt(v,false).budget=="2 CONTINUES LEFT");
    v.continues.reset();
    ResultPrompt solo(v,true);
    assert(solo.budget=="UNLIMITED CONTINUES" && solo.key[0]=="A" && solo.reselect=="B");
    assert(solo.status[1]=="CPU" && solo.key[1].empty());
    v.can_continue=false;
    v.continues=0;
    ResultPrompt loss(v,true);
    assert(loss.title=="Run over" && loss.action=="NEW RUN" && loss.budget.empty());
    v.panel.enter(Screen::victory);
    assert(ResultPrompt(v,true).title=="Team victory" && ResultPrompt(v,true).action=="NEW RUN");
    v.single=true;
    assert(ResultPrompt(v,true).action=="RETRY FIGHT" && ResultPrompt(v,true).title=="Fight won");
    v.panel.enter(Screen::defeat);
    assert(ResultPrompt(v,true).title=="Team down");
    v.panel.enter(Screen::fight);
    assert(result_sound(before,v.panel,-1)==0);
}
