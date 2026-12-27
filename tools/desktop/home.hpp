#pragma once
#include "menu.hpp"

namespace launcher {
enum class Page { home, run, online, host, code, room, options, collection, career, trophies, practice, library };
enum class Response { idle, play, full, quit, connect, ready, leave, library, sky };

struct Home {
    Page page=Page::home;
    int row=0, party=0, mode=0, length=1, difficulty=1, format=0;
    bool engine=false, failed=false;
    int items=0, team_attack=0, launch=0, special=0;
    int fighter=0, angle=0, zoom=0, career_tab=0, drill=1, practice_team=0;
    unsigned medals=0, clears=0, unlocked_skies=1;
    bool can_cycle_sky() const { return unlocked_skies>1; }
    std::string records[18];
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
    std::string code, roomCode, roomRules, reason;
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
        reason.clear(); code.clear(); roomCode.clear(); roomRules.clear(); ping=-1;
        connected=hostReady=guestReady=false;
    }
    // Keep the player's quick settings for the life of this window. A held
    // Back from the roster must be released before Home can act on it.
    void return_home() {
        row=page==Page::practice ? 3 : page==Page::library ? 4 : party;
        page=origin=Page::home;
        armed=failed=false;
    }
    int count() const {
        if (engine && page==Page::home) return 5;
        if (page==Page::collection) return 3;
        if (page==Page::practice) return 5;
        if (page==Page::options) return origin==Page::home?5:4;
        if (page==Page::online) return 2;
        if (page==Page::code || page==Page::room) return 1;
        return page==Page::run && !party ? 5:4;
    }
    std::string args() const {
        if (page==Page::practice)
            return "practice "+std::to_string(drill)+" "+std::to_string(lengths[length])+" "+
                difficulties[difficulty]+" "+(practice_team==3?"team":formats[practice_team]);
        if (page==Page::code) return "join "+code;
        if (page==Page::host) return std::string("host ")+modes[mode]+" "+std::to_string(lengths[length])+" "+difficulties[difficulty]+modifiers();
        return std::string(party?"couch ":"solo ")+modes[mode]+" "+std::to_string(lengths[length])+
            " "+difficulties[difficulty]+" "+(party?"team":formats[format])+modifiers();
    }
    Response step(int keys) {
        if (!keys) { armed=true; return Response::idle; }
        if (!armed) return Response::idle;
        armed=false;
        const int dir=keys&(left|up)?-1:1;
        if (page==Page::library) return Response::library;
        if (page==Page::collection) {
            if(keys&back) { page=Page::home; row=3; }
            else if(keys&(up|down)) row=(row+3+dir)%3;
            else if(keys&(choose|start)) {
                page=row==0?Page::career:row==1?Page::trophies:Page::practice;
                if(page==Page::practice) drill=std::min(drill,lengths[length]);
                row=0;
            }
        } else if (page==Page::career || page==Page::trophies) {
            if(keys&back) { row=page==Page::career?0:1; page=Page::collection; }
            else if(page==Page::career) {
                if(career_tab==2 && (keys&choose)) {
                    page=Page::library;
                    return Response::library;
                }
                if(career_tab==3 && (keys&choose)) return can_cycle_sky()?Response::sky:Response::idle;
                if(keys&(left|right|up|down|choose)) career_tab=(career_tab+4+dir)%4;
            } else if(keys&(left|right)) { fighter=(fighter+26+dir)%26; angle=0; }
            else if(keys&(up|down)) angle=(angle+360+30*dir)%360;
            else if(keys&choose) zoom=!zoom;
        } else if (page==Page::practice) {
            if(keys&back) { page=Page::collection; row=2; }
            else if(keys&(up|down)) row=(row+5+dir)%5;
            else if(keys&start || (!row && keys&choose)) return Response::play;
            else if(keys&(left|right|choose)) {
                if(row==1) drill=1+(drill-1+lengths[length]+dir)%lengths[length];
                if(row==2) { length=(length+3+dir)%3; drill=std::min(drill,lengths[length]); }
                if(row==3) difficulty=(difficulty+4+dir)%4;
                if(row==4) practice_team=(practice_team+4+dir)%4;
            }
        } else if (engine && ((keys&campaign && setup()) ||
            (page==Page::home && row==4 && (keys&(choose|start))))) {
            origin=page; page=Page::options; row=0;
        } else if (page==Page::options) {
            if (origin==Page::home && !row && keys&choose) {
                page=Page::library;
                return Response::library;
            }
            if (keys&back || keys&start) {
                page=origin;
                row=page==Page::home?4:0;
            } else if(keys&(up|down)) row=(row+count()+dir)%count();
            else if(origin==Page::home && (keys&toggle)) return Response::full;
            else if((row || origin!=Page::home) && (keys&(choose|left|right))) {
                int* values[]={&items,&team_attack,&launch,&special};
                const int counts[]={5,3,4,5};
                int option=row-(origin==Page::home);
                int& value=*values[option];
                value=(value+counts[option]+(keys&left?-1:1))%counts[option];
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
                if (row==3 && engine) { page=Page::collection; row=0; }
                else if (row==3) return Response::full;
                else if (row==2) { page=Page::online; row=0; }
                else {
                    party=row;
                    // Local engine sessions already edit their Run on the roster.
                    if (engine) return Response::play;
                    page=Page::run; row=0;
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
