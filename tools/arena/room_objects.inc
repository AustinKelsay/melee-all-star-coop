/* Included only by the private build of the original All-Star Rest stage. */
#include "room_objects.hpp"
#include <melee/it/kinds/itheart.h>
#include <melee/it/itdraw.h>
#include <melee/it/item.h>
#include <melee/ft/types.h>
#include <melee/lb/types.h>
#include <mu_native.h>
#include <melee/gm/gm_1601.h>

static RestHooks rest_hooks;
static RestScene rest_scene;

MU_EXPORT void last_heart_bind_v4(const RestHooks* hooks)
{
    rest_hooks = *hooks;
}

/* Solo has no player-type switch. Hide the status icon behind the hand
 * instead of painting a rectangle over the hand in the final pass. */
int last_heart_individual(void)
{
    int steps;
    return rest_hooks.solo_steps && rest_hooks.solo_steps(&steps);
}

/* Called after the game assigns team colors, before the recording starts. */
int last_heart_outfit(int fighter,int team_color)
{
    int steps;
    if (fighter<0 || fighter>=26 || !rest_hooks.solo_steps ||
        !rest_hooks.solo_steps(&steps)) return team_color;
    return lh_costume_index(steps,gm_GetNumCostumesForCKind(fighter));
}

/* The sky callback is active only during a walking Sanctuary. Replace
 * its two player plates in the final camera pass, leaving match tags alone. */
int last_heart_room_tags(void)
{
    return rest_hooks.sky && rest_hooks.sky()!=0;
}

void last_heart_attack(Fighter* fp)
{
    if(!rest_hooks.attack || !rest_scene.targets || fp->player_idx>=2 ||
       fp->is_sleeping || fp->is_sub_fighter) return;
    float boxes[20];
    unsigned count=0;
    for(int i=0;i<4;++i) {
        HitCapsule* h=&fp->x914[i];
        if(h->state!=HitCapsule_Unk2 && h->state!=HitCapsule_Unk3) continue;
        float* b=boxes+5*count++;
        b[0]=h->x58.x; b[1]=h->x58.y;
        b[2]=h->x4C.x; b[3]=h->x4C.y;
        b[4]=h->scale;
    }
    rest_hooks.attack(mu_replay_frame_index(),fp->player_idx,boxes,count);
}

/* The item stays in the stage's item list until stage teardown. Only
 * rendering follows the confirmed vote. Never move its simulation position
 * from the render callback, even for one frame of an undo. */
static void rest_model(HSD_GObj* gobj, intptr_t pass, unsigned index)
{
    RestPose pose;
    rest_hooks.pose(index, &pose);
    if (!pose.visible) return;

    HSD_JObj* root = GET_JOBJ(gobj);
    HSD_JObj* gem = HSD_JObjGetChild(root);
    Vec3 before, scale;
    HSD_JObjGetTranslation(root, &before);
    HSD_JObjGetScale(root, &scale);
    float turn = HSD_JObjGetRotationY(gem);
    Vec3 where = {pose.x, pose.y, before.z};
    pose.scale *= 0.72f;
    Vec3 size = {scale.x*pose.scale, scale.y*pose.scale, scale.z*pose.scale};
    HSD_JObjSetTranslate(root, &where);
    HSD_JObjSetScale(root, &size);
    HSD_JObjSetRotationY(gem, 1.5707963f + pose.angle);
    it_8026EECC(gobj, pass);
    HSD_JObjSetRotationY(gem, turn);
    HSD_JObjSetScale(root, &scale);
    HSD_JObjSetTranslate(root, &before);
}

static void rest_heart_draw(HSD_GObj* gobj, intptr_t pass)
{
    Item* item = gobj->user_data;
    unsigned index = item->xDD4_itemVar.heart.xDDC;
    rest_model(gobj,pass,index);
    /* The fifth hit shows the earned Heart without creating a second pickup. */
    if (!index && rest_scene.targets) rest_model(gobj,pass,2);
}

static int rest_start(Ground_GObj* stage)
{
    if (!rest_hooks.scene || !rest_hooks.scene(&rest_scene)) return 0;
    unsigned mask = 0;
    for (int i=0; i<rest_scene.hearts; i++) {
        Vec3 pos = {rest_scene.x[i], rest_scene.height, 0};
        Item_GObj* obj = it_80283AE4(stage, &pos, i);
        if (!obj) continue;
        Item* heart = obj->user_data;
        /* Use the Heart's stationary animation. No ordinary grab, fall,
         * timeout or write to vanilla All-Star inventory on destruction. */
        heart->xDD4_itemVar.heart.xDD8.b0 = false;
        heart->x40_vel = (Vec3){0,0,0};
        itHeart_Logic8_PickedUp(obj);
        it_8026B3A8(obj);
        obj->render_cb = rest_heart_draw;
        mask |= 1u << i;
    }
    rest_hooks.spawned(mask, rest_scene.count);
    return 1;
}

#include "campaign_ui.inc"

static void rest_trophies(Ground_GObj* stage)
{
    for (int i=0; i<rest_scene.next_count; ++i)
        grHeal_8021F4E8(grHeal_8021F70C(rest_scene.next[i]), Ground_801C3FA4(stage,58+i));
    {
        HSD_GObj* course = GObj_Create(HSD_GOBJ_CLASS_STAGE,5,0);
        if (course) GObj_SetupGXLink(course, lh_course, 3, 1);
        if(rest_scene.targets) for(int i=0;i<5;++i) {
            lh_targets[i]=GObj_Create(HSD_GOBJ_CLASS_STAGE,5,0);
            if(lh_targets[i]) GObj_SetupGXLink(lh_targets[i],lh_target,3,2);
        }
        rest_hooks.on_course(course!=NULL);
    }
    /* Fill from the tree towards the portal. The map's joint numbers
     * start at the distant end. Sort by actual stage positions. */
    HSD_JObj* holders[26];
    Vec3 positions[26];
    for (int i=0; i<26; ++i) {
        HSD_JObj* holder = Ground_801C3FA4(stage, grHeal_803E83B8[i]);
        Vec3 pos;
        lb_8000B1CC(holder, NULL, &pos);
        int j=i;
        while (j>0 && (positions[j-1].z < pos.z ||
                        (positions[j-1].z == pos.z && positions[j-1].x > pos.x))) {
            holders[j] = holders[j-1];
            positions[j] = positions[j-1];
            --j;
        }
        holders[j] = holder;
        positions[j] = pos;
    }
    for (int i=0; i<rest_scene.count; ++i)
        grHeal_8021F628(grHeal_8021F70C(rest_scene.ids[i]), holders[i]);
}
