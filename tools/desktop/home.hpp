#pragma once
#include "menu.hpp"

namespace launcher {
enum class Page { home, run };
enum class Response { idle, play, full, quit };

struct Home {
    Page page=Page::home;
    int row=0, party=0, mode=0, length=1, difficulty=1, format=0;
    bool armed=false, fullscreen=false;
    static constexpr const char* modes[]={"allstar","adventure","roguelike","bossrush"};
    static constexpr const char* formats[]={"duel","wave","cpu"};
    static constexpr const char* difficulties[]={"easy","normal","hard","veryhard"};
    static constexpr int lengths[]={7,13,25};
    int count() const { return page==Page::home?3:party?4:5; }
    std::string args() const {
        return std::string(party?"couch ":"solo ")+modes[mode]+" "+std::to_string(lengths[length])+
            " "+difficulties[difficulty]+" "+(party?"team":formats[format]);
    }
    Response step(int keys) {
        if (!keys) { armed=true; return Response::idle; }
        if (!armed) return Response::idle;
        armed=false;
        if (keys&back) {
            if (page==Page::home) return Response::quit;
            page=Page::home; row=party;
        } else if (keys&display) fullscreen=!fullscreen;
        else if (keys&(up|down)) row=(row+count()+((keys&up)?-1:1))%count();
        else if (page==Page::home) {
            if (keys&(choose|start)) {
                if (row==2) return Response::full;
                party=row; page=Page::run; row=0;
                if (keys&start) return Response::play;
            }
        } else if ((keys&start) || (row==0 && (keys&choose))) return Response::play;
        else if (keys&(left|right|choose)) {
            auto turn=[&](int& i,int n){ i=(i+n+((keys&left)?-1:1))%n; };
            if (row==1) {
                turn(mode,4);
                if (mode==3) length=0;
            } else if (row==2) turn(length,3);
            else if (row==3) turn(difficulty,4);
            else if (row==4) turn(format,3);
        }
        return Response::idle;
    }
};
}
