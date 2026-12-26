#pragma once
#include "menu.hpp"

namespace launcher {
enum class Page { home, run, online, host, code, room, options };
enum class Response { idle, play, full, quit, connect, ready, leave };

struct Home {
    Page page=Page::home;
    int row=0, party=0, mode=0, length=1, difficulty=1, format=0;
    bool engine=false, failed=false;
    int items=0, team_attack=0, launch=0, special=0;
    Page origin=Page::home;
    std::string modifiers() const {
        if (!items && !team_attack && !launch && !special) return {};
        return " "+std::to_string(items)+std::to_string(team_attack)+std::to_string(launch)+std::to_string(special);
    }
    bool armed=false, fullscreen=false;
    static constexpr const char* modes[]={"allstar","adventure","roguelike","bossrush"};
    static constexpr const char* formats[]={"duel","wave","cpu"};
    static constexpr const char* difficulties[]={"easy","normal","hard","veryhard"};
    static constexpr int lengths[]={7,13,25};
    static constexpr const char* alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::string code, roomCode, roomRules;
    int cursor=0, ping=-1;
    bool hosting=false, connected=false, hostReady=false, guestReady=false;
    std::string connection() const {
        if (!connected) return "ROOM CODE";
        return ping<0?"CONNECTED":"CONNECTED   /   "+std::to_string(ping)+" ms";
    }
    bool ready() const { return hosting?hostReady:guestReady; }
    bool setup() const { return page==Page::run || page==Page::host; }
    void type(int ch) {
        if (ch>='a' && ch<='z') ch-='a'-'A';
        if (code.size()<4 && ((ch>='A' && ch<='Z') || (ch>='0' && ch<='9')))
            code.push_back(char(ch));
    }
    void leave() {
        page=Page::online; row=hosting?0:1; armed=false;
        code.clear(); roomCode.clear(); roomRules.clear(); ping=-1;
        connected=hostReady=guestReady=false;
    }
    int count() const {
        if (page==Page::options) return 5;
        if (page==Page::online) return 2;
        if (page==Page::code || page==Page::room) return 1;
        return page==Page::run && !party ? 5:4;
    }
    std::string args() const {
        if (page==Page::code) return "join "+code;
        if (page==Page::host) return std::string("host ")+modes[mode]+" "+std::to_string(lengths[length])+" "+difficulties[difficulty]+modifiers();
        return std::string(party?"couch ":"solo ")+modes[mode]+" "+std::to_string(lengths[length])+
            " "+difficulties[difficulty]+" "+(party?"team":formats[format])+modifiers();
    }
    Response step(int keys) {
        if (!keys) { armed=true; return Response::idle; }
        if (!armed) return Response::idle;
        armed=false;
        if (engine && ((keys&campaign && setup()) ||
            (page==Page::home && row==3 && (keys&(choose|start))))) {
            origin=page; page=Page::options; row=0;
        } else if (page==Page::options) {
            if (keys&back || keys&start || (!row && keys&choose)) {
                page=origin;
                row=page==Page::home?3:0;
            } else if(keys&(up|down)) row=(row+5+(keys&up?-1:1))%5;
            else if(keys&toggle) return Response::full;
            else if(row && (keys&(choose|left|right))) {
                int* values[]={&items,&team_attack,&launch,&special};
                const int counts[]={5,3,4,5};
                int& value=*values[row-1];
                value=(value+counts[row-1]+(keys&left?-1:1))%counts[row-1];
            }
        } else if (keys&back) {
            if (page==Page::home) return Response::quit;
            if (page==Page::room) return Response::leave;
            if (page==Page::code && !code.empty()) code.pop_back();
            else if (page==Page::host || page==Page::code) leave();
            else { row=page==Page::online?2:party; page=Page::home; }
        } else if (keys&display) fullscreen=!fullscreen;
        else if (page==Page::room) {
            if (connected && (keys&(choose|start))) return Response::ready;
        } else if (page==Page::code) {
            if (code.size()==4) {
                if (keys&(choose|start)) return Response::connect;
            } else if (keys&choose) type(alphabet[cursor]);
            else if (keys&(left|right|up|down))
                cursor=(cursor+36+((keys&left)?-1:(keys&right)?1:(keys&up)?-6:6))%36;
        } else if (keys&(up|down)) row=(row+count()+((keys&up)?-1:1))%count();
        else if (page==Page::home) {
            if (keys&(choose|start)) {
                if (row==3) return Response::full;
                if (row==2) { page=Page::online; row=0; }
                else {
                    party=row; page=Page::run; row=0;
                    if (keys&start) return Response::play;
                }
            }
        } else if (page==Page::online) {
            if (keys&(choose|start)) {
                hosting=row==0;
                page=hosting?Page::host:Page::code;
                cursor=row=0;
            }
        } else if ((keys&start) || (row==0 && (keys&choose)))
            return page==Page::host ? Response::connect:Response::play;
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
