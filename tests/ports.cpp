// Exercise the pinned runtime's real pad queues across changes of opponent.
#include "slippi_port_inputs.h"
#include "../tools/arena/probe.hpp"
#include <cassert>

using namespace slippi;

struct Peer {
    PortInputs inputs;
    std::deque<Pad> history[PLAYER_COUNT_MAX];
    explicit Peer(int port) {
        inputs.main=port;
        inputs.bind_campaign();
    }
    void setup(int count) {
        assert(inputs.campaign_pads(count,history));
        assert(inputs.humans==count);
        assert(inputs.partner(0)==(count>=3 ? 2 : -1));
        assert(inputs.partner(1)==(count>=4 ? 3 : -1));
    }
};

static void exchange(Peer& sender,Peer& receiver,int frame,uint8_t value) {
    auto& a=sender.inputs;
    auto& b=receiver.inputs;
    const int second=a.partner(a.main);
    std::deque<std::unique_ptr<Pad>> main;
    main.push_back(std::make_unique<Pad>(frame));
    main.front()->buf[0]=uint8_t(value+1);
    if (second>=0) {
        Pad pad(frame);
        pad.buf[0]=value;
        a.local_partner(pad);
        const auto echo=a.local_output(a.index(second),frame,7);
        assert(echo.latest_frame==frame && echo.data.front()==value);
    }
    const auto packet=a.packet(main);
    assert(!packet.empty());
    assert(b.receive(packet.data(),packet.size(),a.main,receiver.history).ok);
    assert(b.pads[a.main].front()->buf[0]==value+1);
    if (second>=0) {
        assert(b.pads[second].front()->buf[0]==value);
        assert(receiver.history[second].front().buf[0]==value);
    }
}

static void time_correction() {
    // Online 814 was Yoshi's rightward input at replay frame 691. On 820
    // a burst through 815 contradicted the predictions from 814 onward.
    // An immediate second poll for 821 displaced 814 before the rollback.
    Peer host(0);
    host.setup(3);
    const int port=host.inputs.partner(0);
    for (int frame=814; frame<=821; ++frame) {
        Pad pad(frame);
        pad.buf[2]=frame==814 ? 80 : 0;
        host.inputs.local_partner(pad);
    }
    const int count=ROLLBACK_MAX_FRAMES;
    const int now=820, latest=815, finalized=813;
    assert(coop_probe::partner_history_fits(now,latest,count));
    const bool extra=coop_probe::allow_advance(port,now,finalized,count);
    auto reply=host.inputs.local_output(host.inputs.index(port),now+extra,count);
    const auto offset=(reply.latest_frame-814)*PAD_FULL_SIZE;
    assert(offset>=0 && offset+2<int(reply.data.size()) && reply.data[offset+2]==80);
    assert(coop_probe::allow_advance(port,now,finalized+1,count));
    assert(coop_probe::allow_advance(-1,now,finalized,count));
    for (int gap=1;gap<=count+1;++gap)
        assert(coop_probe::allow_advance(3,now,now-gap,count)==(gap<count));
}

int main() {
    time_correction();
    Peer host(0),guest(1);
    for (auto* p:{&host,&guest}) {
        p->setup(2);
        assert(!p->inputs.campaign_pads(1,p->history));
        assert(!p->inputs.campaign_pads(5,p->history));
        p->setup(4); // two regular CPUs, then both models after the fork
    }
    exchange(host,guest,1,21);
    exchange(guest,host,1,31);
    for (auto* p:{&host,&guest}) {
        p->setup(4); // a repeated setup poll must keep the first confirmed pads
        assert(!p->inputs.pads[2].empty() && !p->inputs.pads[3].empty());
        p->setup(3);
        assert(!p->inputs.pads[2].empty());
        assert(p->inputs.pads[3].empty() && p->history[3].empty());
        p->setup(2); // Sanctuary
        assert(p->inputs.partner_send.empty() && p->history[2].empty());
        assert(p->inputs.pads[2].empty() && p->inputs.pads[3].empty());
        assert(!p->inputs.pads[1-p->inputs.main].empty()); // do not discard main pads
        p->inputs.pads[1-p->inputs.main].clear();
        p->setup(3);
    }
    exchange(host,guest,1,41);
    exchange(guest,host,1,51);
    assert(guest.inputs.partner_send.empty() && host.inputs.pads[3].empty());
    // Selections and StartSlippiGame reset the previous active queues.
    // The new fourth seat starts at frame one too.
    for (auto* p:{&host,&guest}) {
        for (auto& queue:p->inputs.pads) queue.clear();
        p->inputs.partner_send.clear();
        p->setup(4);
    }
    exchange(host,guest,1,61);
    exchange(guest,host,1,71);
    PortInputs ordinary;
    assert(!ordinary.campaign_pads(4,host.history));
    assert(ordinary.humans==2 && ordinary.partner(0)==-1);
}
