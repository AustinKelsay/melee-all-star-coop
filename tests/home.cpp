#include "home.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace launcher;
    Home h;
    auto tap=[&](int k) {
        assert(h.step(0)==Response::idle);
        auto action=h.step(k);
        assert(h.step(k)==Response::idle);
        return action;
    };
    assert(h.step(choose)==Response::idle);
    assert(tap(choose)==Response::idle && h.page==Page::run);
    assert(tap(start)==Response::play && h.args()=="solo allstar 13 normal duel");
    tap(down); tap(right); tap(right); tap(right);
    assert(h.args()=="solo bossrush 7 normal duel");
    tap(down); tap(right); tap(down); tap(left); tap(down); tap(right);
    assert(h.args()=="solo bossrush 13 easy wave");
    tap(right); assert(h.args()=="solo bossrush 13 easy cpu");
    tap(back); tap(down); tap(choose);
    assert(h.args()=="couch bossrush 13 easy team" && h.count()==4);
    tap(up); tap(down); assert(h.row==0);
    tap(down); tap(right); assert(h.args()=="couch allstar 13 easy team");
    tap(back); tap(down); tap(choose);
    assert(h.page==Page::online && h.row==0);
    tap(choose);
    assert(h.page==Page::host && h.count()==4 && tap(start)==Response::connect);
    tap(back); tap(down); tap(choose);
    assert(h.page==Page::code);
    tap(choose); tap(right); tap(choose); tap(back);
    assert(h.code=="A" && tap(start)==Response::idle);
    tap(down); tap(choose); h.type('z'); h.type('2');
    assert(h.code=="AHZ2" && tap(choose)==Response::connect);
    h.page=Page::room;
    assert(tap(choose)==Response::idle);
    h.connected=true;
    assert(h.connection()=="CONNECTED");
    h.ping=8;
    assert(h.connection()=="CONNECTED   /   8 ms");
    assert(tap(choose)==Response::ready && tap(back)==Response::leave);
    h.leave();
    assert(h.page==Page::online && h.row==1);
    tap(back); tap(down); assert(tap(choose)==Response::full);
    assert(tap(back)==Response::quit);
    h=Home{};
    h.engine=true;
    tap(up); tap(up); tap(choose);
    assert(h.page==Page::collection);
    tap(choose);
    assert(h.page==Page::career);
    tap(left); assert(h.career_tab==3);
    tap(right); assert(h.career_tab==0);
    tap(back); tap(down); tap(choose); tap(left);
    assert(h.page==Page::trophies && h.fighter==25);
    tap(up); tap(choose); assert(h.angle==330 && h.zoom);
    tap(right); assert(h.fighter==0 && h.angle==0);
    tap(back); tap(down); tap(choose); tap(down); tap(right);
    assert(h.page==Page::practice && tap(start)==Response::play && h.args()=="practice 2 13 normal duel");
    tap(back); tap(back); tap(down); tap(choose);
    assert(h.page==Page::options && tap(toggle)==Response::full);
    tap(down); tap(left);
    tap(down); tap(right);
    tap(down); tap(left);
    tap(down); tap(left);
    tap(back);
    assert(h.page==Page::home && h.row==4);
    tap(down); tap(choose);
    assert(h.args()=="solo allstar 13 normal duel 4134");
    tap(campaign);
    tap(start);
    assert(h.page==Page::run && h.row==0);
    tap(back); tap(down); tap(down); tap(choose); tap(choose);
    assert(h.args()=="host allstar 13 normal 4134");
    std::cout<<"PASS controller menu, hold, return, local presets and online room\n";
}
