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
    tap(back); tap(down); assert(tap(choose)==Response::full);
    assert(tap(back)==Response::quit);
    std::cout<<"PASS controller menu, hold, return, scaling, modes and couch\n";
}
