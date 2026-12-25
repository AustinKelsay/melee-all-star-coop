#include "play.hpp"
#include "sweep_prompt.hpp"
#ifndef COOP_HUD_TEST
#include "host.h"
#include "cosmetic_mods.h"
#endif
#include "meadow.hpp"
#include "results.hpp"
#include "select.hpp"
#include "journey.hpp"

namespace local_play {
using namespace campaign;
using namespace art;

#ifndef COOP_HUD_TEST
// The game owns the draw. Decode the result animation from the local disc
// off-thread, then pack 4x4 tiles in GX's separate AR and GB planes.
void* result_pose(unsigned fighter,bool win) {
    constexpr int n=FighterPose::side;
    struct Texture {
        alignas(32) uint8_t bytes[n*n*4];
        bool tried=false, ready=false;
    };
    static Texture textures[2][26];
    static Texture* pending=nullptr;
    static std::future<FighterPose::Bytes> job;
    if(fighter>=26) return nullptr;
    auto& tex=textures[win][fighter];
    if(pending && job.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        const auto pixels=job.get();
        if(pixels.size()==sizeof pending->bytes) {
            for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
                const auto* rgba=pixels.data()+4*(y*n+x);
                auto* tile=pending->bytes+64*((y/4)*(n/4)+x/4)+2*((y%4)*4+x%4);
                tile[0]=rgba[3]; tile[1]=rgba[0]; tile[32]=rgba[1]; tile[33]=rgba[2];
            }
            pending->ready=true;
        }
        pending=nullptr;
    }
    if(!pending && !tex.tried) {
        pending=&tex;
        tex.tried=true;
        job=std::async(std::launch::async,FighterPose::pose,int(fighter),win);
    }
    return tex.ready?tex.bytes:nullptr;
}

#endif

// Panel feedback follows the host convention (move, accept, back).
void menu_sound(int kind) {
    room_audio::play(kind==1 ? room_audio::cursor : kind==2 ? room_audio::confirm : room_audio::cancel);
}

static std::string fight_callout(const View& v) {
    const auto& fight=v.upcoming;
    if (fight.path==Path::gauntlet) {
        const auto twist=fight.twist==Twist::none ? "" : std::string(fight.twist_label())+"  ·  ";
        return twist+"DOUBLE STAKES  ·  WIN FOR "+prize_text(fight.prize_on_win(false),v.true_solo());
    }
    const unsigned lead=fight.stocks(fight.opponents[0]);
    const bool single=fight.enemy_count==1;
    if (fight.twist!=Twist::none) {
        const auto title=std::string(fight.twist_label())+"  ·  ";
        switch (fight.twist) {
        case Twist::blitz: return title+"START AT +"+std::to_string(blitz_damage)+"%";
        case Twist::hyper: return title+team_combat_summary({hyper_attack,hyper_defense});
        case Twist::giant: return title+(single ? "GIANT RIVAL POWERED UP" : "FIRST RIVAL POWERED UP");
        case Twist::metal: return title+(single ? "HEAVY METAL RIVAL" : "HEAVY METAL RIVALS");
        case Twist::tiny_swarm:
            return title+(single ? std::to_string(lead)+" STOCKS" :
                          lead>1 ? std::to_string(lead)+" STOCKS EACH" : "TINY RIVALS");
        case Twist::enrage: return title+(fight.captain?"CAPTAIN  ·  ":"")+"PRO SPEEDS UP ON STOCK LOSS";
        default: return title+fight.twist_detail();
        }
    }
    if (v.encounter==v.total) {
        if (fight.finale==Finale::boss)
            return single ? "BOSS FINALE  ·  "+std::to_string(lead)+" STOCKS" :
                   fight.stocks(fight.opponents[1])==lead ? "BOSS DUO FINALE  ·  "+std::to_string(lead)+" STOCKS EACH" :
                   "BOSS WAVE FINALE";
        if (fight.finale==Finale::encore || fight.captain)
            return single ? "ENCORE FINALE  ·  "+std::to_string(lead)+" STOCKS" :
                   lead>1 ? "ENCORE FINALE  ·  FIRST RIVAL HAS "+std::to_string(lead)+" STOCKS" : "ENCORE FINALE";
    }
    if (fight.finale==Finale::boss)
        return single ? "BOSS  ·  "+std::to_string(lead)+" STOCKS" :
               fight.stocks(fight.opponents[1])==lead ? "BOSS DUO  ·  "+std::to_string(lead)+" STOCKS EACH" :
               "BOSS WAVE";
    if (fight.captain)
        return single ? "CAPTAIN  ·  "+std::to_string(lead)+" STOCKS" :
               lead>1 ? "CAPTAIN  ·  FIRST RIVAL HAS "+std::to_string(lead)+" STOCKS" : "CAPTAIN WAVE";
    return "";
}

static void draw_fight_callout(Canvas& c,const View& v,float age) {
    if (age<=0 || age>=2.5f) return;
    const auto text=fight_callout(v);
    if (text.empty()) return;
    const float t=std::min({1.f,age/.2f,(2.5f-age)/.35f});
    const float alpha=t*t*(3-2*t);
    // Physical top edge in both aspect ratios. In 4:3 this sits above
    // the native link bar and between the stock and goal cards.
    const float y=360-.5f*c.size.y/c.scale+26-6*(1-alpha);
    const float width=std::min(550.f,c.heading->CalcTextSizeA(23*c.scale,10000,0,text.c_str()).x/c.scale);
    const float half=width/2+24;
    c.chip(640-half,y-18,2*half,36,fade_color(ink,.84f*alpha));
    const auto tint=fade_color(gold,alpha);
    for (int side:{-1,1}) c.glint(640+side*(half-13),y,7,tint);
    c.label(640,y,23,tint,text,true,width);
}

static void draw_partner_callout(Canvas& c,coop_probe::PartnerTactic tactic) {
    using T=coop_probe::PartnerTactic;
    const char* text=tactic==T::Focus ? "PARTNER: FOCUS TARGET" :
                     tactic==T::Protect ? "PARTNER: PROTECT P1" :
                     tactic==T::Safe ? "PARTNER: PLAY SAFE" : "PARTNER: SPLIT LANES";
    const float y=360-.5f*c.size.y/c.scale+70;
    // Between the compact stock card and the native match timer.
    c.chip(270,y-17,254,34,fade_color(ink,.88f));
    c.glint(283,y,7,accent[0]);
    c.label(403,y,21,white,text,true,222);
}

static void draw_rivals(Canvas& c, const View& v, float compact_top) {
    const auto& fight=v.upcoming;
    const auto& stocks=*v.rivals;
    const bool wide=c.size.x>=1.7f*c.size.y;
    const auto [x,y,w]=rival_layout(fight,wide,compact_top);
    const auto remaining=stocks.total-stocks.taken();
    const auto color=remaining==1 ? accent[1] : gold;
    const auto reward=stock_reward(fight);
    const float height=wide?218:fight.enemy_count==3?118:96;
    c.panel(x,y,w,height+(reward.empty()?0:28));
    if (!reward.empty()) c.label(x+w/2,y+height+7,19,gold,reward,true,w-24);
    const std::string name=fight.twist==Twist::enrage ? (v.enraged?"ENRAGED":"ENRAGE") :
                           fight.twist==Twist::tiny_swarm ? fight.twist_label() :
                           fight.captain && v.encounter!=v.total ? "Captain" : v.true_solo() ? (v.encounter==v.total?"Finale":"Rivals") : finale_name(fight.finale);
    const auto count=std::to_string(remaining)+" LEFT";
    if (wide) {
        c.glint(x+27,y+27,9,gold);
        c.label(x+99,y+27,24,white,name,true,122);
        c.line(x+14,y+49,x+w-14,y+49,IM_COL32(255,211,115,90));
        c.label(x+w/2,y+194,21,color,remaining==1?"LAST STOCK":count);
    } else {
        c.label(x+w/2,y+19,20,color,name+"    /    "+count,true,w-20);
    }
    for (unsigned i=0;i<fight.enemy_count;++i) {
        const auto fighter=fight.opponents[i];
        const float cy=y+(wide?(fight.enemy_count==3?62+43*i:72+58*i):48+28*i);
        const auto left=stocks.left[i];
        c.stock(x+21,cy,wide?25:22,fighter);
        c.label(x+(wide?100:92),cy,wide?21:19,left?white:dim,rival_name(fight,i),true,wide?125:111);
        const float center=x+(wide?w/2:190), row=cy+(wide?22:0);
        if (!left) {
            c.label(center,row,17,dim,"OUT");
            continue;
        }
        const auto max=fight.stocks(fighter);
        const float step=max==3 ? (wide?48:26) : wide?62:34;
        for (unsigned j=0;j<max;++j) {
            const float px=center+step*(float(j)-.5f*(max-1));
            c.chip(px-step/2+2,row-5,step-4,10,j<left?color:steel);
        }
    }
}

static void versus_fighter(Canvas& c,float x,unsigned id,const std::string& name,
                           ImU32 color,const std::string& tag) {
    c.plate(x-116,216,232,236,color);
    if (auto* face=fighters.portrait(id)) {
        // Pull back for wide faces and the shared Ice Climbers cell.
        const bool full=id==1 || id==4 || id==5 || id==14 || id==15 || id==24;
        // Apply the same slant in screen and UV space to avoid shearing.
        const float cut=full?0.f:38.f, width=full?130.f:206.f, height=158.f;
        const float left=x-width/2-3, top=244, u=cut/width, v=height/width*136/188;
        c.d->AddImageQuad(face->GetTexRef(),c.pt(left+cut,top),c.pt(left+width,top),
            c.pt(left+width-cut,top+height),c.pt(left,top+height),
            {u,0},{1,0},{1-u,v},{0,v});
    } else {
        c.glint(x,317,54,color);
    }
    c.chip(x-86,219,180,30,color);
    c.label(x+4,234,20,ink,tag,true,153);
    c.plate(x-119,396,223,56,silver,ink);
    const bool icon=c.stock(x-89,424,30,id);
    c.label(x+(icon?9:-8),424,26,white,name,true,icon?157:190);
}

// Cover any automated navigation on the first draw. The renderer can skip
// directly to a native intro, GAME! or a controllable frame at any point.
static void intermission(Canvas& c, const View& v, float age, bool warp) {
    c.backdrop();
    const float t=std::clamp(age/.14f,0.f,1.f);
    const float slide=54*(1-t)*(1-t);
    const auto& fight=v.upcoming;
    const auto number=std::to_string(v.encounter);
    const auto hearts=std::to_string(v.hearts)+(v.true_solo()?(v.hearts==1?" HEART":" HEARTS"):v.hearts==1 ? " SHARED HEART" : " SHARED HEARTS");
    if (v.walking) {
        c.plate(262,135,756,60,gold);
        c.label(640,165,29,gold,v.revote ? "VOTES SPLIT    /    NO HEART SPENT" : "FIGHT "+number+" CLEAR");
        c.label(640-slide,279,107,ink,"Sanctuary");
        c.label(640-slide,272,107,white,"Sanctuary");
        c.chrome_rule(138,350,1004);
        c.glint(148+974*t,351,15,white);
        for (unsigned i=0;i<v.players();++i) {
            const float x=i ? 984 : 296;
            c.plate(x-122,382,244,62,port_color(i));
            c.port_badge(x-59,411,i);
            c.label(x+33,411,39,white,std::to_string(v.damage[i])+"%");
        }
        c.label(640,411,28,gold,hearts,true,364);
        c.label(640,485,26,v.prize.any() ? accent[0] : accent[1],result_line(v,false),true,1100);
        const auto award=rest_trophy(v);
        if (roguelike(v)) {
            const auto& stop=v.journey.markets[v.encounter];
            const auto& bag=v.journey.inventory;
            std::string receipt="+"+coins(bag.last_income);
            if (bag.grew_heart) receipt+="    /    Heart Seed    +1 HEART";
            if (stop.receipt) receipt+="    /    "+offer_name(stop.offer(v.journey.choice[v.encounter]==1,stop.receipt-1),v.true_solo());
            c.label(640,543,23,gold,receipt+"    /    "+coins(bag.coins)+" LEFT",true,1110);
            const auto effects=win_effects(bag);
            if (!effects.empty()) c.label(640,582,21,accent[0],effects,true,1050);
        } else if (fight.path==Path::cache) c.label(640,543,23,gold,"CACHE     /     +1 SHARED HEART");
        else if (fight.path==Path::refuge) c.label(640,543,23,gold,"REFUGE     /     ONE FIGHTER HEALED");
        else if (fight.path==Path::shrine) c.label(640,543,23,gold,v.true_solo()?"SHRINE     /     P1 AT 0%":"SHRINE     /     BOTH AT 0%");
        else if (fight.path==Path::spring) c.label(640,543,23,gold,"SPRING     /     RECOVER UP TO "+std::to_string(Journey::spring)+"% EACH");
        else if (!award.empty()) c.label(640,543,23,gold,"NEW TROPHY     /     "+award);
    } else {
        const FieldPreview card(fight,v.encounter==v.total);
        // Use the top margin for powered teams. The portrait sweep and
        // the two-row bonus strip keep their full height.
        const auto power=team_combat_summary(preview_combat(v));
        const auto rules=match_modifiers(v);
        std::string badge=power.empty() ? "" : "TEAM POWER    /    "+power;
        if (!rules.empty()) badge+=(badge.empty()?"":"    /    ")+rules;
        const float top=badge.empty()?68:10;
        c.plate(394,top,492,54,gold);
        c.label(640,top+26,27,gold,std::string(v.single?"PRACTICE":"ALL-STAR")+"    /    FIGHT "+number+" / "+std::to_string(v.total));
        c.label(640,top+107,63,ink,fight.name,true,1070);
        c.label(640,top+102,63,white,fight.name,true,1070);
        if (!badge.empty()) {
            const float width=std::min(940.f,c.heading->CalcTextSizeA(26*c.scale,10000,0,badge.c_str()).x/c.scale);
            c.plate(640-width/2-28,158,width+56,44,gold,ink);
            c.label(640,179,26,accent[0],badge,true,width);
        }
        for (unsigned i=0;i<v.players();++i) {
            const auto id=v.panel.fighter[i];
            versus_fighter(c,(v.true_solo()?325:201+231*i)-slide,id,names[id],port_color(i),
                std::string(i?"P2":"P1")+"     /     "+std::to_string(team_opening(v.journey.inventory,fight.twist,v.damage[i]))+"%");
        }
        for (unsigned i=0;i<fight.enemy_count;++i) {
            if (fight.enemy_count==3) {
                const float y=258+80*i;
                c.plate(756+slide,y-36,436,72,gold);
                c.stock(806+slide,y,46,fight.opponents[i]);
                c.label(1008+slide,y,32,white,card.opponent[i],true,325);
            } else versus_fighter(c,(fight.enemy_count==1 ? 960 : 848+231*i)+slide,
                fight.opponents[i],card.opponent[i],gold,i?"RIVAL 2":"RIVAL 1");
        }
        c.chip(615,211,106,268,ink);
        c.chip(627,211,82,268,gold);
        c.plate(556,293,168,106,gold,ink);
        c.label(640,345,82,gold,"VS",true,123);
        c.glint(691,219,15,white);
        c.label(349,490,26,gold,v.single?"NO CAREER CREDIT":hearts);
        c.label(931,490,26,white,cpu_level(fight,true));
        c.chrome_rule(129,537,1022);
        c.plate(402,554,476,46,gold);
        c.label(640,577,24,gold,card.feature.empty()?(v.true_solo()?"1 VS "+std::to_string(fight.enemy_count):"DOUBLES"):card.feature,true,435);
        const bool has_offer=!offer_text(fight).empty();
        const bool has_twist=fight.twist!=Twist::none;
        if (has_offer) c.label(640,624,23,white,bonus_line(v,fight),true,1110);
        else if (has_twist) c.label(640,624,23,white,fight.twist_detail(),true,1110);
        else if (fight.extra_stocks()) c.label(640,624,23,white,stock_rule(fight),true,1110);
        const std::string secondary=has_offer && has_twist ? std::string(fight.twist_label())+"    /    "+fight.twist_detail() :
            has_offer && fight.extra_stocks() ? stock_rule(fight) : "";
        const auto bonuses=active_bonuses(v,false);
        if (!secondary.empty()) c.label(640,bonuses.empty()?664:650,19,gold,secondary,true,1110);
        bonus_strip(c,bonuses,secondary.empty()?674:688,"ACTIVE BONUSES");
    }
    if (t<1) {
        // Move a single slanted edge across the opaque cover in 140 ms.
        const float edge=-185+1470*t;
        c.d->PushClipRect(c.pt(0,0),c.pt(1280,720),true);
        c.d->AddQuadFilled(c.pt(edge+173,0),c.pt(1480,0),c.pt(1480,720),c.pt(edge,720),cobalt);
        for (int i=0;i<3;++i)
            c.line(edge+173+6*i,0,edge+6*i,720,i==0?steel:i==1?white:silver,6);
        c.d->PopClipRect();
    }
    if (warp && age<.22f) {
        const float fade=1-age/.22f;
        c.d->AddRectFilled({0,0},c.size,fade_color(gold,.82f*fade*fade));
        c.glint(640,345,142*fade,fade_color(white,fade));
    }
}

void draw(ImFont* heading, ImFont* body) {
    if (!enabled()) return;
    const auto frame=render_frame();
    const auto& v=*frame.view;
    const auto& menu=v.panel;
    const auto page=menu.screen;
    const int native_page=room_objects::page.load();
    if(native_page==LH_MAIN) return;
    Canvas c{heading,body};
    c.sky=v.sky.look;
    if (c.scale<=0) return;
    static unsigned seen_departures=0;
    const bool departed=v.departures!=seen_departures;
    seen_departures=v.departures;
    static std::optional<unsigned> combat_attempt;
    if (!v.combat_screen() || v.game_over || frame.intro) combat_attempt.reset();
    if (v.game_over || frame.intro) return; // Keep the game's full scene visible.
#ifndef COOP_HUD_TEST
    if (page!=Screen::fight && !fighters.prepared() && host::disc_fst_size())
        fighters.prepare(host::cosmetics::standard_stock_icon,host::cosmetics::standard_portrait);
#endif
    // Only transitions produce sound. A renderer reset or another draw of
    // the same snapshot must not replay feedback.
    static Panel previous;
    static float entered=0;
    static bool warp=false;
    if ((is_result(page) || page==Screen::loading) &&
        (previous.screen!=page || previous.ballot!=menu.ballot || departed)) {
        entered=c.time;
        warp=departed && !v.walking;
    }
    if (page==Screen::rest && v.classic) {
        int sound=0;
        if (previous.screen!=Screen::rest) sound=2;
        else if (menu.ballot!=previous.ballot) sound=3;
        else if (menu.map_fight!=previous.map_fight) sound=!menu.map_fight?3:previous.map_fight?1:2;
        else if (menu.history!=previous.history) sound=menu.history?2:3;
        else if (menu.locked!=previous.locked) sound=2;
        else if (menu.choice!=previous.choice) sound=1;
        if (sound) menu_sound(sound);
    }
    const bool grid=page==Screen::lobby && v.classic && !v.practice && !v.setup.open &&
                    !v.preview.open && !v.gallery.open;
    static bool was_grid=false;
    static Setup previous_rules;
    if (page==Screen::lobby && (!v.game_select || v.roster_visible)) {
        if (previous_rules.open!=v.setup.open) menu_sound(v.setup.open?2:3);
        else if (v.setup.open && (previous_rules.row!=v.setup.row || previous_rules.edits!=v.setup.edits))
            menu_sound(1);
        previous_rules=v.setup;
    }
    if (native_page==LH_RULES && v.setup.open) return;
    if (v.game_select && v.setup.open && v.roster_visible) {
        rules_bar(c,v,team_select());
        c.settings(v.setup,v.rules_summary,solo(),v.inputs[v.seat>=0?v.seat:0].pad,true,v.seat>=0 || v.from_launcher,v.from_launcher);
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
    if (grid && was_grid && previous.locked==menu.locked) {
        if (int cue=menu.selection_sound(previous)) menu_sound(cue);
    }
    was_grid=grid;
    previous=menu;
    static unsigned shown=0;
    const auto awards=v.awards ? v.awards->fresh() : 0;
    if (awards && awards!=shown && page!=Screen::victory) menu_sound(2);
    shown=awards;
    if (v.walking || (page==Screen::loading && v.classic)) {
        static HeartSound heart;
        static room_audio::TargetSound targets;
        const bool loading=page==Screen::loading;
        const auto pickup=heart.update(v.portal,loading);
        if (pickup) room_audio::play(pickup);
        const auto& rush=v.portal.rush;
        for (auto cue:targets.update(!loading && rush ? rush->broken : 0,rush && rush->cleared))
            if (cue) room_audio::play(cue);
        if (loading) intermission(c,v,c.time-entered,warp);
        else draw_meadow(c,v,frame.camera);
        return;
    }
    if (page==Screen::fight) {
        static double started=0;
        if (combat_attempt!=v.attempts) {
            combat_attempt=v.attempts;
            started=ImGui::GetTime();
        }
        draw_fight_callout(c,v,float(ImGui::GetTime()-started));
        // In 4:3 the canvas is vertically centered. Keep both cards below
        // the game's own ping text at the physical top of the window.
        const float compact_top=360-.5f*c.size.y/c.scale+48;
        if (v.partner_banner) draw_partner_callout(c,*v.partner_banner);
        if (v.rivals && native_page!=LH_FIGHT) draw_rivals(c,v,compact_top);
        if (v.enrage_banner) {
            c.plate(469,116,342,48,gold,IM_COL32(168,24,43,255));
            c.label(640,140,30,gold,"RIVAL ENRAGED!");
        }
        // The stock counter already names Captains and Tiny Swarms.
        const auto& fight=v.upcoming;
        const auto headline=fight.twist==Twist::none ? fight.theme : fight.twist_label();
        if (native_page!=LH_FIGHT && headline && !v.rivals) {
            const auto level=v.enraged ? "PRO "+fight.reaction_text(true) :
                             fight.twist==Twist::item_scramble ? fight.twist_detail() : cpu_level(fight,true);
            const auto number="FIGHT "+std::to_string(v.encounter)+" / "+std::to_string(v.total);
            if (c.size.x >= 1.7f*c.size.y) {
                // Leave a separate card for a simultaneous Heart goal.
                const float top=v.challenge==Challenge::none ? 22 : 232;
                c.panel(1093,top,173,122);
                c.glint(1118,top+26,10,gold);
                c.label(1191,top+26,19,gold,number,true,122);
                c.line(1107,top+49,1252,top+49,IM_COL32(255,211,115,90));
                c.label(1179,top+72,23,white,headline,true,157);
                c.label(1179,top+99,20,gold,level,true,155);
            } else {
                // The bonus sits on the right. Keep the clock in the middle clear.
                c.panel(20,compact_top,228,74);
                c.glint(40,compact_top+23,8,gold);
                c.label(144,compact_top+23,22,white,headline,true,185);
                c.label(134,compact_top+51,20,gold,level,true,212);
            }
        }
        if (native_page!=LH_FIGHT && v.challenge != Challenge::none) {
            const auto text = describe(v.challenge,fight.extra_stocks(),v.true_solo());
            const auto reward=goal_reward(v.upcoming);
            const auto color = v.meter.pending ? gold : v.meter.on_target ? accent[0] : accent[1];
            if (c.size.x >= 1.7f*c.size.y) {
                // Mirror the native link panel in the unused right margin.
                c.panel(1093,22,173,196);
                c.glint(1121,48,10,gold);
                if (roguelike(v)) c.label(1191,48,18,gold,"+1 HEART   +"+coins(v.journey.inventory.goal_income()),true,122);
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
                c.panel(x-105,y,210,100);
                c.label(x,y+20,20,gold,std::string(text.title)+(v.single?"":"   "+reward),true,192);
                c.label(x,y+41,18,white,text.first,false,192);
                c.label(x,y+61,18,white,text.second,false,192);
                c.label(x,y+84,21,color,v.meter.detail,true,192);
            }
        }
        // Surface active team resources & bonuses (Hearts, Coins, Clean Sweep,
        // Roguelike relics, Adventure stop) in the unused left margin during fights,
        // or as a sleek compact bottom pill in 4:3 when bonuses are active.
        if (v.classic && !v.single && (native_page!=LH_FIGHT || roguelike(v) || !active_bonuses(v,true).empty())) {
            const auto bonuses=active_bonuses(v,true);
            if (c.size.x >= 1.7f*c.size.y) {
                const float top=v.native ? 226.f : 22.f;
                const bool has_coins=roguelike(v);
                const bool has_cont=v.continues.has_value();
                const float meta_h=has_coins && has_cont ? 124.f : (has_coins || has_cont ? 102.f : 78.f);
                const bool shown=!bonuses.empty();
                const float h=std::min(698.f-top,meta_h+(shown ? 16.f+42.f*bonuses.size() : 0.f));
                c.panel(14,top,173,h,shown?accent[0]:gold);
                c.glint(38,top+24,9,shown?accent[0]:gold);
                c.label(110,top+24,20,shown?accent[0]:gold,shown?"BONUSES":"TEAM",true,118);
                c.line(28,top+44,173,top+44,IM_COL32(255,211,115,90));
                c.label(100,top+64,20,v.hearts?gold:dim,std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"),true,156);
                float y=top+88;
                if (has_coins) {
                    c.label(100,y,19,gold,coins(v.journey.inventory.coins),true,156);
                    y+=23;
                }
                if (has_cont) {
                    c.label(100,y,17,dim,std::to_string(*v.continues)+(*v.continues==1?" CONTINUE":" CONTINUES"),true,156);
                }
                if (shown) {
                    const float list_y=top+meta_h+4;
                    c.line(28,list_y,173,list_y,IM_COL32(110,241,238,80));
                    bonus_column(c,bonuses,100,list_y+4,top+h-6);
                }
            } else bottom_bonuses(c,bonuses);
        }
        if (!v.native) return;
        const auto& link = frame.link;
        const auto signal = link.desync ? accent[1] : link.waiting >= 6 || !link.ping ? gold : accent[0];
        const auto ping = link.ping ? std::to_string(link.ping)+" ms" : "-- ms";
        const auto rolls = std::to_string(link.rollbacks);
        const auto peak = std::to_string(link.depth)+"f";
        const auto stalls = std::to_string(link.stalls);
        // The default wide window has room to the left of the game.
        // In narrow windows use a single line above the timer instead.
        if (c.size.x >= 1.7f*c.size.y) {
            c.panel(14,22,173,190);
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
            c.plate(317,4,646,31,signal);
            c.label(391,19,19,signal,link.status(),true,119);
            c.label(699,19,19,white,ping+"     Rollbacks "+rolls+"     Peak "+peak+"     Stalls "+stalls,false,490);
        }
        return;
    }
    if (is_result(page) && !(v.classic && v.recap.open)) {
        if(native_page>=LH_WIN) return;
        draw_results(c,v,solo(),c.time-entered);
        return;
    }
    const bool rest=page==Screen::rest, lobby=page==Screen::lobby, loading=page==Screen::loading;
    c.backdrop(rest && v.classic && !menu.map_fight && !menu.history);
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
    const bool editable = v.classic && !pair && !v.from_launcher && !v.practice && !streaming;
    if (grid) {
        fighter_grid(c,v,cpu,editable);
        return;
    }
    if (lobby && v.setup.open) {
        c.settings(v.setup,v.rules_summary,cpu,v.inputs[pair?v.seat:0].pad,false,pair || v.from_launcher,v.from_launcher);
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
        draw_recap(c,v);
        return;
    }
    const auto progress = std::to_string(v.encounter)+" / "+std::to_string(v.total);
    const auto resources = v.single ? std::string("Single fight    /    No career credit") : std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts")+"     /     "+
        (v.continues ? std::to_string(*v.continues)+(*v.continues==1?" continue":" continues") : "Unlimited continues");
    const std::string category = v.single ? "FIGHT PRACTICE" : v.classic ? std::string(v.classic->label())+"     /     "+
        (v.true_solo() ? "SOLO" : cpu ? "SOLO + CPU" : pair ? mode : v.practice?"PRACTICE":v.campaign_title()) : mode;
    c.plate(475,40,330,48);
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
        v.true_solo()?"Run interrupted. Close the window to start over.":"The players lost sync or a teammate left. Close the window to start over.";
    if (loading && v.objective==Objective::active)
        sub=v.true_solo()?"Clean Sweep    /    Survive every fight.":"Clean Sweep    /    Both players must survive each fight.";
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
        c.plate(448,465,384,56,accent[1]);
        c.label(640,493,26,gold,"NO CONTEST");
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
    const PartnerLabel partner(v.setup,v.panel.fighter[1]);
    for(int i=0;i<int(v.players());++i) {
        const float x=i?948:332;
        const auto color=port_color(i);
        const bool locked=menu.locked[i];
        c.panel(x-185,270,370,194);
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
        if (locked) c.chip(x-88,403,176,36,color);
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
            c.plate(x-129,508,258,71);
            c.label(x,543,31,white,options[j]);
            for(int i=0;i<(cpu?1:2);++i) if (unsigned(menu.choice[i])==j) {
                float badge=x+(i?98:-98);
                c.chip(badge-18,525,36,36,port_color(i));
                c.label(badge,543,20,ink,i?"P2":"P1");
            }
        }
    } else if (lobby && v.single) {
        const auto& rules=*v.classic;
        c.label(640,510,23,gold,std::string("SEED  ")+std::to_string(rules.seed)+
            "     /     AI   "+rules.ai_label()+"     /     ITEMS   "+rules.items_label());
        c.label(640,557,24,white,"Start at "+std::to_string(opening_damage(v.upcoming.twist,0))+"%    /    Unlimited retries    /    No career credit",false);
        c.label(640,594,19,dim,v.true_solo()?"Y    Change fight or rules":cpu?"Y    Change fight, partner or rules":"P1    Y    Change fight or rules before Ready");
    } else if (lobby) {
        const auto sweep=sweep_prompt(v,cpu);
        for (int i=0;i<2;++i) {
            float x=i?948:332;
            if (cpu && i) {
                c.label(x,500,20,gold,"Y    /    CHANGE PARTNER");
                continue;
            }
            const bool in=menu.opted[i];
            c.chip(x-153,480,306,42,in?port_color(i):ink);
            c.label(x,500,20,in?ink:port_color(i),sweep.label[i],true,284);
        }
        c.label(640,554,23,white,sweep.message,false,1100);
        if (v.classic) {
            const auto& r=*v.classic;
            c.label(640,590,19,dim,std::string("STAGES   ")+r.stage_label()+"       /       AI   "+r.ai_label()+
                "       /       ITEMS   "+r.items_label()+"       /       LINEUP   "+r.lineup_label()+
                "       /       GOALS   "+r.goals_label()+"       /       FINALE   "+r.finale_label(),true,1110);
            c.label(185,64,19,port_color(pair?v.seat:0),"HOLD "+guide_prompt(v,cpu)+"     TROPHIES",true,285);
            if (v.encounter==1)
                c.label(1095,64,19,port_color(pair?v.seat:1),"HOLD "+guide_prompt(v,cpu,true)+"     ROUTE MAP",true,315);
            if (const auto& best=room_options().best; !v.practice && !best.empty())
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
            c.label(i?949:331,650,22,port_color(i),std::string(i?"P2     ":"P1     ")+commands);
        }
        if (lobby && !v.single) c.label(640,689,19,dim,"P1    /    Y    RUN SETTINGS BEFORE READY");
        return;
    }
    if (pair && v.inputs[v.seat].pad) {
        c.label(640,650,23,port_color(v.seat),rest?"STICK    CHOOSE       A    VOTE":"STICK    CHOOSE       X    CLEAN SWEEP       A    READY");
        return;
    } else if (pair) {
        c.label(640,650,23,port_color(v.seat),rest?"A / D    CHOOSE       F    VOTE":"A / D    CHOOSE       H    CLEAN SWEEP       F    READY");
        c.label(640,685,18,dim,v.practice?"Practice fights are automatic. Focus your window to vote.":"WASD  Move     F  Attack     G  Special     H  Jump     R  Shield     T  Grab",false);
        return;
    }
    c.label(331,650,22,port_color(0),rest?"P1     A / D    MOVE       F    VOTE":"P1     W A S D    MOVE       F    CONFIRM");
    c.label(949,650,22,port_color(1),streaming ? "P2     REMOTE     /     A OR F TO CONFIRM" : rest?"P2     ARROWS    MOVE       J    VOTE":"P2     ARROWS    MOVE       J    CONFIRM");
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
