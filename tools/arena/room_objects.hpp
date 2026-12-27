#pragma once
// Private C boundary. Both libraries use the same x86-64 layout. Stage
// creation only sees the confirmed route. Drawing cannot spend a Heart.
typedef struct RestScene {
    int hearts, count, ids[26];
    float x[2], height;
    int next_count, next[3], targets;
} RestScene;
typedef struct RestPose {
    int visible;
    float x, y, scale, angle;
} RestPose;
enum { LH_OFF, LH_MAIN, LH_RULES, LH_FIGHT, LH_SELECT, LH_LOAD, LH_REST, LH_RECAP, LH_CHOICE, LH_WIN, LH_CONTINUE, LH_OVER,
       LH_MAP, LH_TROPHY, LH_CAREER, LH_GUIDE, LH_HANDOFF };
/* Game! stays visible until the engine actually switches to the Direct roster.
 * The confirmed result can arrive several ticks after this scene change. */
static inline int lh_scene_page(int kind, int major, int minor)
{
    if (kind != LH_HANDOFF) return kind;
    return major == 8 && minor == 0 ? LH_HANDOFF : LH_OFF;
}
typedef struct LHVertex {
    float x,y,z,s,t;
    unsigned color;
} LHVertex;
typedef struct LHMesh {
    const LHVertex* vertices;
    const unsigned char* atlas;
    unsigned count;
    unsigned short width,height;
} LHMesh;
typedef struct CampaignPage {
    int kind, cursor, rows, count, total, players, goal;
    char text[19][164];
    /* Use the last reserved label slot without moving the v2 image pointers. */
    int cue, age, section;
    /* One-based model requests. A hidden encounter has none. */
    int model[4], angle, zoom;
    unsigned forks, path_a, path_b, revealed;
    const LHMesh* mesh[4];
    int goods[3];
    int reset_roster;
    int paused; /* One-based pausing port, zero during active play. */
    int no_contest; /* Native VS accepted the local pause exit. */
    float widen; /* Renderer projection scale. 1 at the original aspect. */
    int medal,stats[4];
    int hover[2]; /* Current one-based fighter under each hand, zero off the grid. */
    /* Local art only. Team numbers use the game's 1-based costume lookup. */
    unsigned char (*team_costume)(int,int);
    const unsigned char* art;
    unsigned char team[4];
    int gamepad;
    void* poses[2];
    unsigned char (*costume_count)(unsigned char);
    int outfit; /* One-based Solo override, zero for team costumes. */
} CampaignPage;
static inline int lh_costume_index(int steps,int count)
{
    return count>0 ? (steps%count+count)%count : 0;
}
typedef struct RestHooks {
    int (*scene)(RestScene*);
    void (*pose)(unsigned,RestPose*);
    void (*page)(CampaignPage*);
    void (*gate)(RestPose*);
    void (*target)(unsigned,RestPose*);
    void (*spawned)(unsigned,int);
    void (*on_course)(int);
    void (*attack)(int frame,unsigned slot,const float* sweeps,unsigned count);
    unsigned (*sky)(void);
    int (*solo_steps)(int* steps);
} RestHooks;

#ifdef __cplusplus
#include "portal.hpp"
#include <atomic>
#include <cstddef>
static_assert(offsetof(CampaignPage,poses)==3312,"Preserve the game v2 page layout");

namespace room_objects {
// The native replay producer can replace a predicted attack with a miss.
// Retain more than the entire prediction window and read only on confirmation.
struct Strikes {
    struct Tick { int frame=-1; unsigned mask=0; };
    static constexpr int capacity=32;
    Tick ticks[2][capacity]{};
    void record(int frame,unsigned slot,unsigned mask) {
        if(frame>=0 && slot<2) ticks[slot][frame%capacity]={frame,mask};
    }
    unsigned read(int frame,unsigned slot) const {
        if(frame<0 || slot>=2) return 0;
        const auto& tick=ticks[slot][frame%capacity];
        return tick.frame==frame?tick.mask:0;
    }
};
inline std::atomic<unsigned> sky{0};
inline std::atomic<int> cue{0};
inline std::atomic<int> page{LH_OFF};
inline std::atomic<bool> bound{false};
inline std::atomic<unsigned> items{0};
inline std::atomic<bool> course{false};
inline std::atomic<bool> stands{false};

template<typename Plan>
inline std::vector<unsigned> defeated(const Plan& plan, unsigned cleared) {
    std::array<bool,26> seen{};
    std::vector<unsigned> ids;
    while(cleared) {
        const auto& fight=plan[--cleared];
        for(unsigned j=0;j<fight.enemy_count;++j) {
            const auto id=fight.opponents[j];
            if(id>=seen.size() || seen[id]) continue;
            seen[id]=true;
            ids.push_back(id);
        }
    }
    return ids;
}
inline RestScene scene(const campaign::Run& run) {
    using campaign::Portal;
    RestScene out{};
    out.hearts=run.hearts()?(run.true_solo()?1:2):0;
    out.x[0]=Portal::spot[0]; out.x[1]=Portal::spot[1];
    out.height=Portal::height;
    const auto& fight=run.upcoming();
    for(unsigned i=0;i<fight.enemy_count && out.next_count<3;++i)
        if(fight.opponents[i]<26) out.next[out.next_count++]=fight.opponents[i];
    out.targets=run.target_rush_slot().has_value();
    // Keep stations available when the fifth target restores an empty pool.
    if(out.targets && !out.hearts) out.hearts=run.true_solo()?1:2;
    const auto ids=defeated(run.itinerary(),run.number());
    for(auto id:ids) {
        // The stage uses one shared Zelda/Sheik trophy.
        if(id==19) id=18;
        if(std::find(out.ids,out.ids+out.count,int(id))==out.ids+out.count)
            out.ids[out.count++]=int(id);
    }
    return out;
}
inline RestPose reward(const campaign::TargetRush& rush) {
    if(!rush.cleared) return {};
    auto last=std::max_element(rush.broken_frame.begin(),rush.broken_frame.end());
    const int age=rush.frame-*last;
    if(age<0 || age>=54) return {};
    auto point=rush.targets[last-rush.broken_frame.begin()];
    return {1,float(point.x),point.y+age*.38f,std::min(1.f,(54-age)/16.f),age*.1f};
}
constexpr int travel=14;
inline RestPose pose(const campaign::Portal& room,unsigned i) {
    using namespace campaign;
    if(i>=2) return {};
    const float clock=std::max(0,room.vote_frame)/60.f;
    const float x=Portal::spot[i], y=Portal::height;
    RestPose p{1,x,y+.55f*std::sin(clock*2.7f+i),1,.56f*std::sin(clock*1.75f+i)};
    if(room.treatment()!=Choice::save) {
        const auto target=i?Choice::heal_b:Choice::heal_a;
        const int age=room.vote_frame-room.pickup_frame;
        if(room.treatment()!=target || age<0 || age>=travel) return {};
        const float t=float(age)/travel, u=t*t*(3-2*t);
        const auto& f=room.fighters[i];
        p.x=x+(f.frame>=0?f.x-x:0)*u;
        p.y=y+(f.frame>=0?f.y+10-y:0)*u+12*t*(1-t);
        p.scale=1-.75f*t*t;
        p.angle=3.14159f*t;
    } else {
        const auto& origin=room.return_origin[i];
        const int age=room.vote_frame-room.return_frame[i];
        if(room.return_frame[i]>=0 && origin.frame>=0 && age>=0 && age<20) {
            const float t=age/20.f;
            p.x=origin.x+(x-origin.x)*t;
            p.y=(origin.y+10)*(1-t)+p.y*t+36*t*(1-t);
            p.angle+=3.14159f*(1-t);
            p.scale=.35f+.65f*t;
        }
    }
    return p;
}
}
#endif
