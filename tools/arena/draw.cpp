#include "play.hpp"
#include "sweep_prompt.hpp"
#include "audio.h"
#include "meadow.hpp"
#include "results.hpp"
#include "select.hpp"
#include "journey.hpp"

namespace local_play {
using namespace campaign;
using namespace art;

static void draw_rivals(Canvas& c, const View& v, float compact_top) {
    const auto& fight=v.upcoming;
    const auto& stocks=*v.rivals;
    const bool wide=c.size.x>=1.7f*c.size.y;
    const auto [x,y,w]=rival_layout(fight,wide,compact_top);
    const auto remaining=stocks.total-stocks.taken();
    const auto color=remaining==1 ? accent[1] : gold;
    const auto reward=stock_reward(fight);
    const float height=wide?218:96;
    c.box(x,y,w,height+(reward.empty()?0:28),IM_COL32(13,15,37,232),13);
    if (!reward.empty()) c.label(x+w/2,y+height+7,19,gold,reward,true,w-24);
    const std::string name=fight.twist==Twist::enrage ? (v.enraged?"ENRAGED":"ENRAGE") :
                           fight.twist==Twist::tiny_swarm ? fight.twist_label() :
                           fight.captain ? "Captain" : finale_name(fight.finale);
    const auto count=std::to_string(remaining)+" LEFT";
    if (wide) {
        c.glint(x+27,y+27,9,gold);
        c.label(x+99,y+27,24,white,name,true,122);
        c.line(x+14,y+49,x+w-14,y+49,IM_COL32(255,211,115,90));
        c.label(x+w/2,y+194,21,color,remaining==1?"LAST STOCK":count);
    } else {
        c.label(x+w/2,y+19,20,color,name+"    /    "+count,true,w-20);
    }
    for (unsigned i=0;i<2;++i) {
        const auto fighter=fight.opponents[i];
        const float cy=y+(wide?72+58*i:48+28*i);
        const auto left=stocks.left[i];
        c.label(x+(wide?w/2:80),cy,wide?21:19,left?white:dim,rival_name(fight,i),true,wide?154:139);
        const float center=x+(wide?w/2:190), row=cy+(wide?22:0);
        if (!left) {
            c.label(center,row,17,dim,"OUT");
            continue;
        }
        const auto max=fight.stocks(fighter);
        const float step=wide?62:34;
        for (unsigned j=0;j<max;++j) {
            const float px=center+step*(float(j)-.5f*(max-1));
            c.box(px-step/2+2,row-5,step-4,10,j<left?color:IM_COL32(75,71,99,255),4);
        }
    }
}

// The room prepares its next scene behind this short cut. It never waits
// for the animation or for another confirmation.
static void intermission(Canvas& c, const View& v, float age) {
    // Cover automated scene changes immediately. Only the lettering settles
    // into place. Never fade the player's first controllable frame.
    const float t=std::clamp(age/.24f,0.f,1.f);
    const float slide=(1-t)*(1-t);
    if (v.walking) {
        c.landscape();
        c.d->AddRectFilled({0,0},c.size,IM_COL32(5,7,24,100));
    } else {
        c.d->AddRectFilled({0,0},c.size,IM_COL32(0,0,0,255));
    }
    const auto number=std::to_string(v.encounter);
    const auto& fight=v.upcoming;
    const bool rest=v.walking;
    const FieldPreview card(fight,!rest && v.encounter==v.total);
    const auto tint=rest ? accent[0] : gold;
    const auto heading=rest ? (v.revote ? "VOTES SPLIT    /    NO HEART SPENT" : "FIGHT "+number+" CLEAR") :
        (v.single ? "PRACTICE    /    " : "FIGHT ")+number+" / "+std::to_string(v.total)+
        (card.feature.empty() ? "" : "     /     "+card.feature);
    c.label(640,200,30,tint,heading,true,1100);
    const std::string title=rest ? "Sanctuary" : fight.extra_stocks() ?
        card.opponent[0]+"  +  "+card.opponent[1] : rival_pair(fight);
    c.label(640,292-18*slide,88,ink,title,true,1090);
    c.label(640,286-18*slide,88,white,title,true,1090);
    const auto clear=tint & ~IM_COL32_A_MASK;
    const float reach=502-350*slide;
    c.d->AddRectFilledMultiColor(c.pt(640-reach,351),c.pt(640,354),clear,tint,tint,clear);
    c.d->AddRectFilledMultiColor(c.pt(640,351),c.pt(640+reach,354),tint,clear,clear,tint);
    const float spark=std::clamp(age/.6f,0.f,1.f);
    if (spark<1) c.glint(210+860*spark,352,17*std::sin(spark*3.14159f),white);
    const auto carry="P1   "+std::to_string(v.damage[0])+"%       /       P2   "+std::to_string(v.damage[1])+"%";
    const auto hearts=std::to_string(v.hearts)+(v.hearts==1 ? " HEART" : " HEARTS");
    if (rest) {
        for (int i=0;i<2;++i) {
            const float x=i ? 879 : 401;
            c.label(x-62,411,27,accent[i],i?"P2":"P1");
            c.label(x+24,411,42,white,std::to_string(v.damage[i])+"%");
        }
        c.label(640,411,30,gold,hearts);
        c.label(640,485,26,v.prize.any() ? accent[0] : accent[1],result_line(v,false),true,1100);
        const auto award=rest_trophy(v);
        if (roguelike(v)) {
            const auto& stop=v.journey.markets[v.encounter];
            const auto& bag=v.journey.inventory;
            std::string receipt="+"+coins(bag.last_income);
            if (bag.grew_heart) receipt+="    /    Heart Seed    +1 HEART";
            if (stop.receipt) receipt+="    /    "+offer_name(stop.offer(v.journey.choice[v.encounter]==1,stop.receipt-1));
            c.label(640,543,23,gold,receipt+"    /    "+coins(bag.coins)+" LEFT",true,1110);
            const auto effects=win_effects(bag);
            if (!effects.empty()) c.label(640,582,21,accent[0],effects,true,1050);
        } else if (fight.path==Path::cache) c.label(640,543,23,gold,"CACHE     /     +1 SHARED HEART");
        else if (fight.path==Path::spring) c.label(640,543,23,gold,"SPRING     /     RECOVER UP TO "+std::to_string(Journey::spring)+"% EACH");
        else if (!award.empty()) c.label(640,543,23,gold,"NEW TROPHY     /     "+award);
    } else {
        c.label(640,418,31,white,std::string(fight.name)+"      /      "+cpu_level(fight,true));
        if (!offer_text(fight).empty()) c.label(640,476,26,gold,bonus_line(v,fight),true,1100);
        else if (fight.twist!=Twist::none) c.label(640,476,26,gold,fight.twist_detail());
        else if (fight.extra_stocks()) c.label(640,476,26,gold,stock_rule(fight));
        if (v.encounter>1 && !v.single) c.label(640,542,24,dim,carry+"       /       "+hearts);
        if (v.single) c.label(640,542,24,dim,"Single fight    /    No career credit");
    }
}

void draw(ImFont* heading, ImFont* body) {
    if (!enabled()) return;
    const auto v=snapshot();
    const auto& menu=v.panel;
    const auto page=menu.screen;
    Canvas c{heading,body};
    c.sky=v.sky.look;
    if (c.scale<=0) return;
    if (v.game_over || v.intro) return; // Keep the game's full scene visible.
    // Use the host's existing UI chimes and volume control. These are
    // local rendering cues and never feed the match or the vote protocol.
    static Panel previous;
    static float entered=0;
    if ((is_result(page) || page==Screen::loading) && (previous.screen!=page || previous.ballot!=menu.ballot))
        entered=c.time;
    if (page==Screen::rest && v.classic) {
        int sound=0;
        if (previous.screen!=Screen::rest) sound=2;
        else if (menu.ballot!=previous.ballot) sound=3;
        else if (menu.map_fight!=previous.map_fight) sound=!menu.map_fight?3:previous.map_fight?1:2;
        else if (menu.history!=previous.history) sound=menu.history?2:3;
        else if (menu.locked!=previous.locked) sound=2;
        else if (menu.choice!=previous.choice) sound=1;
        if (sound) host::audio_ui_sound(sound);
    }
    const bool grid=page==Screen::lobby && v.classic && !v.practice && !v.setup.open &&
                    !v.preview.open && !v.gallery.open;
    static bool was_grid=false;
    static Setup previous_rules;
    if (v.game_select && v.roster_visible) {
        if (previous_rules.open!=v.setup.open) host::audio_ui_sound(v.setup.open?2:3);
        else if (v.setup.open && (previous_rules.row!=v.setup.row || previous_rules.edits!=v.setup.edits))
            host::audio_ui_sound(1);
        previous_rules=v.setup;
    }
    if (v.game_select && v.setup.open && v.roster_visible) {
        rules_bar(c,v,team_select());
        c.settings(v.setup,v.rules_summary,solo(),v.inputs[v.seat>=0?v.seat:0].pad,true,v.seat>=0);
        was_grid=false;
        previous=menu;
        return;
    }
    if (grid && v.game_select) {
        if (team_select() && v.roster_visible) draw_team_select(c,v,solo());
        else draw_game_select(c,v);
        was_grid=false;
        previous=menu;
        return;
    }
    if (grid && was_grid) {
        if (int cue=menu.selection_sound(previous)) host::audio_ui_sound(cue);
    }
    was_grid=grid;
    previous=menu;
    static unsigned shown=0;
    const auto awards=v.awards ? v.awards->fresh() : 0;
    if (awards && awards!=shown) host::audio_ui_sound(2);
    shown=awards;
    if (v.walking || (page==Screen::loading && v.classic)) {
        static HeartSound heart;
        static room_audio::TargetSound targets;
        const bool loading=page==Screen::loading;
        const auto pickup=heart.update(v.portal,loading);
        const auto hit=targets.update(!loading && v.portal.rush ? v.portal.rush->broken : 0);
        if (hit || pickup) room_audio::play(hit==room_audio::rush_clear || !pickup ? hit : pickup);
        if (loading) intermission(c,v,c.time-entered);
        else draw_meadow(c,v);
        return;
    }
    if (page==Screen::fight) {
        // In 4:3 the canvas is vertically centered. Keep both cards below
        // the game's own ping text at the physical top of the window.
        const float compact_top=360-.5f*c.size.y/c.scale+48;
        if (v.rivals) draw_rivals(c,v,compact_top);
        if (v.enrage_banner) {
            c.box(469,116,342,48,IM_COL32(75,17,30,238),12);
            c.label(640,140,30,gold,"RIVAL ENRAGED!");
        }
        // The stock counter already names Captains and Tiny Swarms.
        const auto& fight=v.upcoming;
        const auto headline=fight.twist==Twist::none ? fight.theme : fight.twist_label();
        if (headline && !v.rivals) {
            const auto level=v.enraged ? "PRO "+std::to_string(policy_delay)+"f" :
                             fight.twist==Twist::item_scramble ? fight.twist_detail() : cpu_level(fight,true);
            const auto number="FIGHT "+std::to_string(v.encounter)+" / "+std::to_string(v.total);
            if (c.size.x >= 1.7f*c.size.y) {
                // Leave a separate card for a simultaneous Heart goal.
                const float top=v.challenge==Challenge::none ? 22 : 232;
                c.box(1093,top,173,122,IM_COL32(13,15,37,235),13);
                c.glint(1118,top+26,10,gold);
                c.label(1191,top+26,19,gold,number,true,122);
                c.line(1107,top+49,1252,top+49,IM_COL32(255,211,115,90));
                c.label(1179,top+72,23,white,headline,true,157);
                c.label(1179,top+99,20,gold,level,true,155);
            } else {
                // The bonus sits on the right. Keep the clock in the middle clear.
                c.box(20,compact_top,228,74,IM_COL32(13,15,37,220),10);
                c.glint(40,compact_top+23,8,gold);
                c.label(144,compact_top+23,22,white,headline,true,185);
                c.label(134,compact_top+51,20,gold,level,true,212);
            }
        }
        if (v.challenge != Challenge::none) {
            const auto text = describe(v.challenge,fight.extra_stocks());
            const auto reward=goal_reward(v.upcoming);
            const auto color = v.meter.pending ? gold : v.meter.on_target ? accent[0] : accent[1];
            if (c.size.x >= 1.7f*c.size.y) {
                // Mirror the native link panel in the unused right margin.
                c.box(1093,22,173,196,IM_COL32(13,15,37,235),13);
                c.glint(1121,48,10,gold);
                if (roguelike(v)) c.label(1191,48,18,gold,"+1 HEART   +"+coins(goal_coins),true,122);
                else c.label(1191,48,20,gold,v.single?"GOAL":reward,true,122);
                c.line(1107,72,1252,72,IM_COL32(255,211,115,90));
                c.label(1179,94,21,white,text.title,true,155);
                c.label(1179,126,20,dim,text.first,false,155);
                c.label(1179,150,20,dim,text.second,false,155);
                c.line(1107,170,1252,170,IM_COL32(255,211,115,90));
                c.label(1179,192,22,color,v.meter.detail,true,159);
            } else {
                // Keep the timer and the native status line clear.
                const bool left_card=headline || fight.captain;
                const float x = left_card ? 1146 : 640 + std::min(414.f,c.size.x/(2*c.scale)-110);
                const float y = left_card ? compact_top : 40;
                c.box(x-105,y,210,100,IM_COL32(13,15,37,220),10);
                c.label(x,y+20,20,gold,std::string(text.title)+(v.single?"":"   "+reward),true,192);
                c.label(x,y+41,18,white,text.first,false,192);
                c.label(x,y+61,18,white,text.second,false,192);
                c.label(x,y+84,21,color,v.meter.detail,true,192);
            }
        }
        if (!v.native) return;
        const auto& link = v.link;
        const auto signal = link.desync ? accent[1] : link.waiting >= 6 || !link.ping ? gold : accent[0];
        const auto ping = link.ping ? std::to_string(link.ping)+" ms" : "-- ms";
        const auto rolls = std::to_string(link.rollbacks);
        const auto peak = std::to_string(link.depth)+"f";
        const auto stalls = std::to_string(link.stalls);
        // The default wide window has room to the left of the game.
        // In narrow windows use a single line above the timer instead.
        if (c.size.x >= 1.7f*c.size.y) {
            c.box(14,22,173,190,IM_COL32(13,15,37,235),13);
            c.d->AddCircleFilled(c.pt(39,48),5*c.scale,signal,12);
            c.label(108,48,22,signal,link.status(),true,117);
            c.line(28,72,173,72,IM_COL32(198,199,228,75));
            auto stat = [&](float y, const char* title, const std::string& value) {
                c.label(67,y,19,dim,title,false,88);
                c.label(144,y,20,white,value,true,66);
            };
            stat(94,"Ping",ping);
            stat(125,"Rollbacks",rolls);
            stat(156,"Peak",peak);
            stat(187,"Stalls",stalls);
        } else {
            c.box(317,4,646,31,IM_COL32(8,10,31,218),8);
            c.label(391,19,19,signal,link.status(),true,119);
            c.label(699,19,19,white,ping+"     Rollbacks "+rolls+"     Peak "+peak+"     Stalls "+stalls,false,490);
        }
        return;
    }
    c.landscape();
    const bool rest=page==Screen::rest, lobby=page==Screen::lobby, loading=page==Screen::loading;
    const bool lost=page==Screen::interrupted;
    const bool cpu = solo();
    if (page==Screen::decision) {
        draw_decision(c,v,cpu);
        return;
    }
    if (rest && v.classic) {
        draw_sanctuary(c, v, cpu);
        return;
    }
    const bool pair = v.seat >= 0;
    auto remote = [&](int i) { return pair && i!=v.seat; };
    const bool streaming = v.inputs[1].remote;
    const char* mode = pair ? (v.seat ? "GUEST    /    P2" : "HOST    /    P1") :
        v.practice ? "ALL-STAR    /    PRACTICE" :
        streaming ? "ALL-STAR    /    REMOTE CO-OP" : "ALL-STAR    /    LOCAL CO-OP";
    const bool editable = v.classic && !pair && !v.practice && !streaming;
    if (grid) {
        fighter_grid(c,v,cpu,editable);
        return;
    }
    if (lobby && v.setup.open) {
        c.settings(v.setup,v.rules_summary,cpu,v.inputs[pair?v.seat:0].pad,false,pair);
        return;
    }
    if (lobby && v.classic && v.preview.open) {
        draw_route_map(c,v);
        return;
    }
    if (lobby && v.classic && v.gallery.open) {
        draw_gallery(c,v);
        return;
    }
    if (is_result(page)) {
        if (v.classic && v.recap.open) draw_recap(c,v);
        else draw_results(c,v,cpu,c.time-entered);
        return;
    }
    const auto progress = std::to_string(v.encounter)+" / "+std::to_string(v.total);
    const auto resources = v.single ? std::string("Single fight    /    No career credit") : std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts")+"     /     "+
        (v.continues ? std::to_string(*v.continues)+(*v.continues==1?" continue":" continues") : "Unlimited continues");
    const std::string category = v.single ? "FIGHT PRACTICE" : v.classic ? std::string(v.classic->label())+"     /     "+
        (cpu ? "SOLO + CPU" : pair ? mode : v.practice?"PRACTICE":v.campaign_title()) : mode;
    c.label(640,64,22,gold,category,true,298);
    for (int s : {-1,1}) {
        c.line(640+s*160,64,640+s*250,64,IM_COL32(255,212,139,115));
        c.glint(640+s*260,64,8,gold);
    }
    std::string title=lobby?"The Last Heart":rest?"Take a breather":
        lost?(editable?"Fight stopped":"Room interrupted"):loading?("Fight 0"+std::to_string(v.encounter)):"Run over";
    if (v.single && lobby) title = "Fight "+progress;
    c.label(640,143,94,IM_COL32(48,29,83,255),title);
    c.label(640,137,94,white,title);
    std::string sub;
    if (lobby) sub=v.practice?"Watch the fights. Make the Heart decision together.":"Two fights. One shared Heart. Pick your fighters.";
    if (rest) sub=menu.ballot>1?"Different votes. Choose again together.":"Fight 1 cleared. Agree on how to use your Heart.";
    if (loading) sub=v.practice && v.encounter==1 ? "Practice    /    Opponents start at 300%" :
        "One stock each    /    Friendly fire on    /    Damage carries over";
    if (rest && menu.ballot==1 && v.objective!=Objective::off)
        sub=v.objective==Objective::active ? "Clean Sweep    /    1 of 2 cleared together. Choose a heal." :
            "Clean Sweep missed. The Run continues. Choose a heal.";
    if (lost) sub=editable?"This fight did not count. Start a new Run with fresh fighters.":
        "The players lost sync or a teammate left. Close the window to start over.";
    if (loading && v.objective==Objective::active)
        sub="Clean Sweep    /    Both players must survive each fight.";
    if (v.classic) {
        if (lobby) sub = std::string(v.classic->mode_label())+(v.practice?" Practice":"")+"    /    "+
            std::to_string(v.total)+" fights    /    "+resources;
    }
    if (v.single) {
        if (lobby) sub=rematch_line(v.upcoming,v.encounter,v.total);
        if (lost) sub="Return to character select to try this fight again.";
    }
    c.label(640,212,26,(rest && v.revote) || v.objective==Objective::earned ?gold:dim,sub,false,1110);
    if (lost) {
        c.heart(640,349+4*std::sin(c.time*2));
        c.label(640,493,26,dim,"NO CONTEST");
        c.label(640,653,25,accent[0],editable ?
            (v.inputs[0].pad?"A    RETURN TO CHARACTER SELECT":"F    RETURN TO CHARACTER SELECT") :
            "CLOSE THE WINDOW TO RESTART");
        return;
    }
    if (lobby && v.challenge!=Challenge::none)
        c.label(640,246,22,gold,(v.single ? "" : "FIGHT 1     /     ")+bonus_line(v,v.upcoming));
    if (loading) {
        c.map(v.encounter);
        c.label(640,650,24,white,"Preparing the fight...",false);
        return;
    }
    if (v.single) {
        c.glint(640,347,35,gold);
        c.label(640,421,22,white,v.classic->label());
    } else {
        c.heart(640,341+5*std::sin(c.time*2));
        c.label(640,434,20,white,std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"));
    }
    const char* options[]={v.hearts?"Save":"Next fight","Heal P1","Heal P2"};
    const PartnerLabel partner(v.setup);
    for(int i=0;i<2;++i) {
        const float x=i?948:332;
        const auto color=accent[i];
        const bool locked=menu.locked[i];
        c.box(x-185,270,370,194,IM_COL32(12,14,41,238),16);
        c.box(x-45,268,90,5,color,2);
        const auto device = v.inputs[i];
        std::string source = device.remote ? (device.pad ? "ONLINE" : "WAITING") : remote(i) ? "PARTNER" : device.port ? "GC PORT " + std::to_string(device.port)
                             : device.pad ? "GAMEPAD" : "KEYBOARD";
        if (cpu && i) source=partner.source;
        std::string seat = i ? "P2" : "P1";
        c.label(x,303,21,color,lobby ? seat+"    /    "+source : seat+"    /    "+names[menu.fighter[i]],true,280);
        if (lobby) {
            c.d->AddCircleFilled(c.pt(x-145,303),7*c.scale,device.active ? gold : IM_COL32(77,75,107,255));
            if (device.active) c.glint(x-145,303,13,white);
        }
        c.label(x,359,rest?67:53,white,rest?std::to_string(v.damage[i])+"%":names[menu.fighter[i]],true,276);
        if (lobby && !(cpu && i) && !remote(i) && !locked && !v.practice) {
            for(int s:{-1,1}) {
                c.line(x+s*149,347,x+s*160,358,color,3);
                c.line(x+s*149,369,x+s*160,358,color,3);
            }
        }
        if (locked) c.box(x-88,403,176,36,color,8);
        std::string status=locked?"READY":"";
        if(rest) status=std::string(locked?"VOTED   /   ":"")+options[unsigned(menu.choice[i])];
        else if(lost || loading) status=lost?"OFFLINE":"LOCKED IN";
        else if(!locked) status=(device.remote && !device.pad) || remote(i)?"WAITING":device.pad?"A   /   READY":i && !pair?"J   /   READY":"F   /   READY";
        if (cpu && i) status=rest ? partner.marker+" PARTNER" : partner.status;
        c.label(x,420,21,locked?ink:color,status);
    }
    if (rest) {
        for (unsigned j=0;j<3;++j) {
            if (!v.hearts && j) break;
            float x=v.hearts ? 640+(int(j)-1)*280 : 640;
            c.box(x-129,508,258,71,IM_COL32(14,15,38,250),12);
            c.label(x,543,31,white,options[j]);
            for(int i=0;i<(cpu?1:2);++i) if (unsigned(menu.choice[i])==j) {
                float badge=x+(i?98:-98);
                c.box(badge-18,525,36,36,accent[i],9);
                c.label(badge,543,20,ink,i?"P2":"P1");
            }
        }
    } else if (lobby && v.single) {
        const auto& rules=*v.classic;
        c.label(640,510,23,gold,std::string("SEED  ")+std::to_string(rules.seed)+
            "     /     AI   "+rules.ai_label()+"     /     ITEMS   "+rules.items_label());
        c.label(640,557,24,white,"Start at 0%    /    Unlimited retries    /    No career credit",false);
        c.label(640,594,19,dim,cpu?"Y    Change fight, partner or rules":"P1    Y    Change fight or rules before Ready");
    } else if (lobby) {
        const auto sweep=sweep_prompt(v,cpu);
        for (int i=0;i<2;++i) {
            float x=i?948:332;
            if (cpu && i) {
                c.label(x,500,20,gold,"Y    /    CHANGE PARTNER");
                continue;
            }
            const bool in=menu.opted[i];
            c.box(x-153,480,306,42,in?accent[i]:ink,12);
            c.label(x,500,20,in?ink:accent[i],sweep.label[i],true,284);
        }
        c.label(640,554,23,white,sweep.message,false,1100);
        if (v.classic) {
            const auto& r=*v.classic;
            c.label(640,590,19,dim,std::string("STAGES   ")+r.stage_label()+"       /       AI   "+r.ai_label()+
                "       /       ITEMS   "+r.items_label()+"       /       LINEUP   "+r.lineup_label()+
                "       /       GOALS   "+r.goals_label()+"       /       FINALE   "+r.finale_label(),true,1110);
            if (r.mode==Mode::classic)
                c.label(185,64,19,accent[pair?v.seat:0],"HOLD "+guide_prompt(v,cpu)+"     TROPHIES",true,285);
            if (v.encounter==1)
                c.label(1095,64,19,accent[pair?v.seat:1],"HOLD "+guide_prompt(v,cpu,true)+"     ROUTE MAP",true,315);
            if (const auto* best=std::getenv("COOP_BEST"); r.mode==Mode::classic && !v.practice && v.seat!=1 && best && *best)
                c.label(640,29,17,dim,best,false,780);
        } else c.label(640,590,19,dim,v.native?"Connected    /    Move to check your input. Ready is final.":pair?"Private rehearsal on this computer. Ready is final.":v.practice?"Confirm to watch. You control the Heart vote.":"Left or right to pick     /     A to ready     /     B to cancel     /     Move to test your seat",false);
    }
    c.line(68,616,1212,616,IM_COL32(106,103,145,100));
    if (cpu) {
        const bool pad=v.inputs[0].pad;
        c.label(640,650,23,accent[0],v.single ? (pad?"STICK    PICK       A    START":"A / D    PICK       F    START") : rest ? (pad?"STICK    CHOOSE       A    CONFIRM":"A / D    CHOOSE       F    CONFIRM") :
            (pad?"STICK    PICK       Y    SETTINGS       X    CLEAN SWEEP       A    START":"A / D    PICK       Y    SETTINGS       H    CLEAN SWEEP       F    START"));
        return;
    }
    if (editable) {
        for (unsigned i=0; i<2; ++i) {
            const bool pad = v.inputs[i].pad;
            const char* commands = pad ? (rest?"STICK   CHOOSE      A   VOTE":"STICK   PICK      A   READY") :
                i ? (rest?"ARROWS   CHOOSE      J   VOTE":"ARROWS   PICK      J   READY") :
                rest?"A / D   CHOOSE      F   VOTE":"A / D   PICK      F   READY";
            c.label(i?949:331,650,22,accent[i],std::string(i?"P2     ":"P1     ")+commands);
        }
        if (lobby && !v.single) c.label(640,689,19,dim,"P1    /    Y    RUN SETTINGS BEFORE READY");
        return;
    }
    if (pair && v.inputs[v.seat].pad) {
        c.label(640,650,23,accent[v.seat],rest?"STICK    CHOOSE       A    VOTE":"STICK    CHOOSE       X    CLEAN SWEEP       A    READY");
        return;
    } else if (pair) {
        c.label(640,650,23,accent[v.seat],rest?"A / D    CHOOSE       F    VOTE":"A / D    CHOOSE       H    CLEAN SWEEP       F    READY");
        c.label(640,685,18,dim,v.practice?"Practice fights are automatic. Focus your window to vote.":"WASD  Move     F  Attack     G  Special     H  Jump     R  Shield     T  Grab",false);
        return;
    }
    c.label(331,650,22,accent[0],rest?"P1     A / D    MOVE       F    VOTE":"P1     W A S D    MOVE       F    CONFIRM");
    c.label(949,650,22,accent[1],streaming ? "P2     REMOTE     /     A OR F TO CONFIRM" : rest?"P2     ARROWS    MOVE       J    VOTE":"P2     ARROWS    MOVE       J    CONFIRM");
    if (rest) {
        if (v.classic) return;
        const auto& stop=route.back();
        c.label(640,688,21,gold,std::string("NEXT     /     ")+stop.name+"     /     "+rival_pair(stop));
    }
    else {
        c.label(331,685,18,dim,"F  Attack     G  Special     H  Jump     R  Shield     T  Grab",false);
        c.label(949,685,18,dim,streaming ? "Stick or WASD to move     X or H for Clean Sweep" : "J  Attack     K  Special     L  Jump     U  Shield     I  Grab",false);
    }
}
}
