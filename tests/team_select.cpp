#include "team_select.hpp"
#include <cassert>
using namespace local_play;
int main() {
    campaign::Panel menu;
    TeamSelect screen;
    auto send=[&](std::initializer_list<uint8_t> bytes) {
        return screen.accept(menu,bytes.begin(),bytes.size());
    };
    auto read=[&] {
        auto v=screen.room(menu,5,false);
        uint8_t bytes[MU_LOBBY_VIEW_SIZE];
        MuLobbyView decoded{};
        assert(mu_lobby_view_decode(bytes,mu_lobby_view_encode(&v,bytes,sizeof bytes),&decoded));
        assert(!(decoded.mode & MU_LOBBY_M_SEARCHING));
        return decoded;
    };
    auto couch=read(); assert(mu_lobby_local_owned(&couch));
    assert(!send({MU_LOBBY_OP_START,0}));
    assert(!send({MU_LOBBY_OP_INVITE}));
    assert(!send({MU_LOBBY_OP_PICK,1}));
    assert(send({MU_LOBBY_OP_PICK,2,0,0}));
    assert(!menu.both() && menu.placed[0] && !menu.placed[1]);
    assert(send({MU_LOBBY_OP_LOCAL_PICK,9,0,0}));
    assert(read().seats[1].pick_ch==9);
    assert(send({MU_LOBBY_OP_LOCAL_UNPICK}));
    assert(menu.placed[0] && !menu.placed[1]);
    screen.paired=true;
    screen.owner=1;
    assert(!send({MU_LOBBY_OP_LOCAL_PICK,7,0,0}));
    assert(send({MU_LOBBY_OP_PICK,7,0,0}));
    assert(menu.fighter[0]==2 && menu.fighter[1]==7 && !(read().flags & MU_LOBBY_F_HOST));
    menu.locked[1]=true;
    assert(!send({MU_LOBBY_OP_UNPICK}));
    screen={};
    screen.solo=true;
    menu={};
    assert(send({MU_LOBBY_OP_CPU_PICK,1,8,0,0}));
    assert(read().seats[1].kind==MU_LOBBY_KIND_CPU && read().seats[1].level==5);
    assert(menu.fighter[1]==8 && !menu.both());
    // Echoing a CPU selection because the room color changed must not
    // reserve the native door for 60 frames and delay the next Rules pick.
    assert(!send({MU_LOBBY_OP_CPU_PICK,1,8,0,1}));
    menu.fighter[1]=20;
    const auto pro=screen.room(menu,7,false,true);
    assert(std::string(pro.seats[1].name)=="PRO" && pro.seats[1].pick_ch==20);
    assert(!screen.accept(menu,std::array<uint8_t,5>{{MU_LOBBY_OP_CPU_PICK,1,8,0,0}}.data(),5,true));
    assert(menu.fighter[1]==20);
    for (uint8_t fighter:{0,7,19}) {
        const std::array<uint8_t,5> pick{MU_LOBBY_OP_CPU_PICK,1,fighter,0,0};
        assert(!screen.accept(menu,pick.data(),5,true,false));
        assert(screen.accept(menu,pick.data(),5,true,true) && menu.fighter[1]==fighter);
    }
}
