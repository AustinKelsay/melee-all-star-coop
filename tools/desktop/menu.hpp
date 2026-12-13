#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>

namespace launcher {
constexpr int width=960, height=580;
struct Viewport {
    double scale, left, top;
    Viewport(int w,int h)
        : scale(std::min(double(w)/width,double(h)/height)),
          left((w-width*scale)/2), top((h-height*scale)/2) {}
    int menu_x(int x) const { return int(std::floor((x+0.5-left)/scale)); }
    int menu_y(int y) const { return int(std::floor((y+0.5-top)/scale)); }
};

inline std::string input_label(unsigned mask, bool pad) {
    if (!mask) return pad?"CONTROLLER":"KEYBOARD";
    std::string ports;
    for (int i=0;i<4;++i) if (mask&(1u<<i)) {
        if (!ports.empty()) ports+=" + ";
        ports+=std::to_string(i+1);
    }
    return (ports.size()==1?"GC PORT ":"GC PORTS ")+ports;
}

// Match the adapter's bit layout. Start and A both launch.
enum Key { left=1, right=2, down=4, up=8, campaign=16, choose=256, back=512, display=1024, toggle=2048, start=4096 };
struct Route { const char *key, *label; };
inline constexpr Route routes[]={
    {"classic","Shuffle"}, {"first","First run"}, {"boss","Boss Duo"}, {"doubles","Doubles"}
};
struct Campaign { const char *key, *label, *description; };
inline constexpr Campaign campaigns[]={
    {"", "Classic", "Fight a shuffled lineup together."},
    {"adventure", "Adventure", "Choose your next rivals and rewards."},
    {"roguelike", "Roguelike", "Visit shops and combine upgrades."}
};
struct Menu {
    int row=0, route=0, mode=0;
    bool fullscreen=false, native=false, cancelled=false, armed=false;

    // Restore only a command the local launcher itself can issue.
    static Menu returning(const std::string& last) {
        if (!last.empty()) {
            Menu m;
            for (m.row=0;m.row<2;++m.row) for (m.route=0;m.route<int(std::size(routes));++m.route)
                for (m.mode=0;m.mode<int(std::size(campaigns));++m.mode)
                    for (bool full:{false,true}) for (bool roster:{false,true}) {
                        m.fullscreen=full;
                        m.native=roster;
                        if (m.command()==last) return m;
                    }
        }
        return {};
    }

    bool step(int keys) {
        if (!keys) { armed=true; return false; }
        if (!armed) return false;
        armed=false;
        if (keys&back) return cancelled=true;
        if (keys&display) fullscreen=!fullscreen;
        else if (keys&(up|down)) row=(row+(keys&up?2:1))%3;
        else if (keys&(choose|start)) return true;
        else if (row!=2) {
            if (keys&campaign) mode=(mode+1)%3;
            if (keys&toggle) native=!native;
            if (keys&(left|right)) route=(route+(keys&left?3:1))%4;
        }
        return false;
    }

    std::string command() const {
        if (cancelled) return {};
        const std::string prefix=fullscreen?"fullscreen ":"";
        if (row==2) return prefix+"play";
        return prefix+(row?"classic ":"solo ")+routes[route].key+(native?" doubles":" grid")+
               (mode ? " "+std::string(campaigns[mode].key) : "");
    }
};
}
