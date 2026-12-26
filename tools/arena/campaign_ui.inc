/* Private build only. The campaign is rendered into the same EFB as Melee.
 * Stage draws use the live camera. Menus run after the last scene camera. */
#include <dolphin/gx.h>
#include <melee/lb/lbaudio_ax.h>
#include <dolphin/mtx.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/state.h>
#include "campaign_font.inc"
#include <string.h>
#include <math.h>

/* GX accepts only addresses in the loaded game image. The host worker
 * supplies immutable source pixels, never a texture address. */
static u8 lh_images[2][160*160*4] __attribute__((aligned(32)));

#define LH_INK 0x091328ffu
#define LH_BLUE 0x182e52ffu
#define LH_RED 0xea3458ffu
#define LH_GOLD 0xffcf59ffu
#define LH_MINT 0x71efe3ffu
#define LH_WHITE 0xfff9eaffu
#define LH_DIM 0xb1cae6ffu

static void lh_begin(void)
{
    GXTexObj font;
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS,GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0,GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_F32,0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0,0,GX_SRC_REG,GX_SRC_VTX,0,GX_DF_NONE,GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY);
    GXInitTexObj(&font,(void*)letters,LH_SIDE,LH_SIDE,GX_TF_IA4,GX_CLAMP,GX_CLAMP,1);
    GXInitTexObjLOD(&font,GX_LIN_MIP_LIN,GX_LINEAR,0,2,0,0,0,GX_ANISO_1);
    GXLoadTexObj(&font,GX_TEXMAP0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0,GX_MODULATE);
    GXSetZMode(0,GX_ALWAYS,0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetAlphaCompare(GX_ALWAYS,0,GX_AOP_AND,GX_ALWAYS,0);
    GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,GX_LO_CLEAR);
    GXSetColorUpdate(1);
    GXSetCurrentMtx(0);
}

static void lh_vertex(float x,float y,u32 color,float s,float t)
{
    GXPosition3f32(x,y,-2);
    GXColor4u8(color>>24,color>>16,color>>8,color);
    GXTexCoord2f32(s,t);
}

static void lh_box(float x,float y,float w,float h,float tilt,u32 color)
{
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    lh_vertex(x+tilt,y,color,.5f,.97f);
    lh_vertex(x+w+tilt,y,color,.5f,.97f);
    lh_vertex(x+w,y+h,color,.5f,.97f);
    lh_vertex(x,y+h,color,.5f,.97f);
    GXEnd();
}

static void lh_text(float x,float y,float size,float limit,u32 color,const char* label)
{
    int width=0, n=0;
    for (const unsigned char* p=(const unsigned char*)label; *p; ++p)
        if (*p>=32 && *p<127) { width+=advances[*p-32]; ++n; }
    if (!width) return;
    float sy=size/LH_EM, sx=width*sy>limit ? limit/width : sy;
    x-=width*sx/2;
    /* Keep the original baseline nine design pixels below the line center.
     * Inset each quad to keep filtered samples inside the transparent gutter. */
    const float inset=2, span=LH_CELL-2*inset, uv=span/LH_SIDE;
    y-=(LH_BASELINE-inset)*sy-size*(9.f/26);
    GXBegin(GX_QUADS,GX_VTXFMT0,n*4);
    for (const unsigned char* p=(const unsigned char*)label; *p; ++p) {
        if (*p<32 || *p>=127) continue;
        int k=*p-32;
        float s=((k%LH_COLS)*LH_CELL+inset)/LH_SIDE;
        float t=((k/LH_COLS)*LH_CELL+inset)/LH_SIDE;
        float l=x-(LH_ORIGIN-inset)*sx,r=l+span*sx,b=y+span*sy;
        lh_vertex(l,y,color,s,t);
        lh_vertex(r,y,color,s+uv,t);
        lh_vertex(r,b,color,s+uv,t+uv);
        lh_vertex(l,b,color,s,t+uv);
        x+=advances[k]*sx;
    }
    GXEnd();
}

static void lh_disc(float x,float y,float r,u32 color)
{
    static const float ring[]={1,.92388f,.70711f,.38268f,0,-.38268f,-.70711f,-.92388f,-1,
        -.92388f,-.70711f,-.38268f,0,.38268f,.70711f,.92388f};
    GXBegin(GX_TRIANGLEFAN,GX_VTXFMT0,18);
    lh_vertex(x,y,color,.5f,.97f);
    for(int i=0;i<=16;++i)
        lh_vertex(x+r*ring[i%16],y+r*ring[(i+4)%16],color,.5f,.97f);
    GXEnd();
}

static u8 lh_surface[3][256*256*4] __attribute__((aligned(32)));

static void lh_model(const LHMesh* mesh,int slot,float x,float y,float size)
{
    if(!mesh) {
        lh_disc(x,y,5,LH_GOLD);
        return;
    }
    GXTexObj texture;
    memcpy(lh_surface[slot],mesh->atlas,sizeof lh_surface[slot]);
    GXInitTexObj(&texture,lh_surface[slot],256,256,GX_TF_RGBA8,GX_CLAMP,GX_CLAMP,0);
    GXInitTexObjLOD(&texture,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
    GXLoadTexObj(&texture,GX_TEXMAP0);
    GXSetColorUpdate(0);
    GXSetZMode(1,GX_ALWAYS,1);
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    for(int k=0;k<4;++k) {
        GXPosition3f32(k==1 || k==2?640:0,k<2?0:480,-98);
        GXColor4u8(255,255,255,255);
        GXTexCoord2f32(0,0);
    }
    GXEnd();
    GXSetColorUpdate(1);
    GXSetZMode(1,GX_LEQUAL,1);
    GXSetZCompLoc(0);
    GXSetAlphaCompare(GX_GREATER,42,GX_AOP_AND,GX_ALWAYS,0);
    for(unsigned start=0;start<mesh->count;start+=65535) {
        unsigned n=mesh->count-start;
        if(n>65535) n=65535;
        GXBegin(GX_TRIANGLES,GX_VTXFMT0,n);
        for(unsigned j=0;j<n;++j) {
            const LHVertex* v=mesh->vertices+start+j;
            u32 c=v->color;
            GXPosition3f32(x+v->x*size,y-v->y*size,-50+v->z*38);
            GXColor4u8(c>>24,c>>16,c>>8,c);
            GXTexCoord2f32(v->s,v->t);
        }
        GXEnd();
    }
    lh_begin();
}

/* Keep world labels legible through camera pans. Rest uses a 22 degree lens. */
static float lh_x[3],lh_y[3];
static void lh_anchor(int i,Mtx m,float x,float y)
{
    float d=-(m[2][0]*x+m[2][1]*y+m[2][3]);
    if(d<1) d=1;
    lh_x[i]=320+263*5.1446f*(m[0][0]*x+m[0][1]*y+m[0][3])/d;
    lh_y[i]=240-240*5.1446f*(m[1][0]*x+m[1][1]*y+m[1][3])/d;
}

/* Change only the light sent to GX. Local cosmetics must never change the
 * stage's saved light descriptors, physics or number of simulation objects. */
typedef struct { u32 key,zenith,haze,star; } LHWeather;
static const LHWeather lh_skies[]={
    {0xdaeaff,0x0a1e66a8,0x626aa035,0xfff7caff},
    {0xaaffe1,0x00385ec0,0x2be7c643,0x8ffffbff},
    {0xffd8af,0xbf5382a8,0xffae4146,0xffefbcff},
    {0xd4beff,0x180c43da,0x613e8139,0xfdb0ffff},
    {0xffe398,0xf9aa3979,0xffcc493d,0xffefb1ff},
    {0xb6ceff,0x11082ddd,0x52358255,0xd7f9ffff}
};

GXColor last_heart_light(GXColor color)
{
    if(!rest_hooks.sky) return color;
    unsigned index=rest_hooks.sky();
    if(!index) return color;
    const u32 key=lh_skies[index-1].key;
    color.r=color.r*(key>>16)/255;
    color.g=color.g*((key>>8)&255)/255;
    color.b=color.b*(key&255)/255;
    return color;
}

static void lh_sky(int tick)
{
    unsigned index=rest_hooks.sky();
    if(!index) return;
    --index;
    const LHWeather* w=&lh_skies[index];
    float phase=tick*.018f;
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    lh_vertex(-260,86,w->zenith,.5f,.97f);
    lh_vertex(260,86,w->zenith,.5f,.97f);
    lh_vertex(260,-16,w->haze,.5f,.97f);
    lh_vertex(-260,-16,w->haze,.5f,.97f);
    GXEnd();
    if(index==2 || index==3 || index==4) {
        float x=-41,y=48;
        for(int j=5;j>0;--j) lh_disc(x,y,10+j*2,0xffde621a);
        lh_disc(x,y,10,w->star);
        if(index==3) lh_disc(x+1,y+1,9.6f,0x140d2aff);
    }
    if(index==1) {
        GXBegin(GX_QUADS,GX_VTXFMT0,4*100);
        for(int i=0;i<100;++i) {
            float x=-180+i*3;
            float y=44+6*sinf(.09f*x+phase)+4*sinf(.18f*x-phase);
            float h=18+7*sinf(x*.22f+phase);
            lh_vertex(x,y,0x47ffd665,.5f,.97f);
            lh_vertex(x+3,y,0x67eaff58,.5f,.97f);
            lh_vertex(x+8,y+h,0x9d95ff03,.5f,.97f);
            lh_vertex(x+5,y+h,0x9d95ff03,.5f,.97f);
        }
        GXEnd();
    }
    for(int i=0;i<55;++i) {
        float x=-155+(i*71)%232,y=13+(i*i*7+i*13)%57;
        float r=.28f+.19f*sinf(phase*3+i);
        if(index==5 && i%4==0) {
            int t=(tick+i*17)%140;
            x-=t*.7f; y=80-t*.55f;
            lh_box(x,y,.45f,9,11,0x9de2ff8c);
        } else if(index==4 || index==2) {
            x+=sinf(i+phase)*4;
            y=((tick+i*47)%350)*.17f;
        }
        lh_disc(x,y,r,w->star);
    }
}

/* Five stage objects. The collision timeline controls visibility, including
 * shatter particles. No item deletion during prediction or rendering. */
static HSD_GObj* lh_targets[5];
static void lh_target(HSD_GObj* obj,intptr_t pass)
{
    if(pass) return;
    unsigned i=0;
    while(i<5 && lh_targets[i]!=obj) ++i;
    if(i>=5) return;
    RestPose p;
    rest_hooks.target(i,&p);
    if(!p.visible) return;
    lh_begin();
    GXLoadPosMtxImm(HSD_CObjGetViewingMtxPtrDirect(HSD_CObjGetCurrent()),0);
    if(p.visible==2) {
        float t=1-p.scale;
        for(int j=0;j<14;++j) {
            float a=j*2.4f;
            float x=p.x+cosf(a)*t*(15+j%5),y=p.y+sinf(a)*t*16+t*9-15*t*t;
            lh_box(x,y,p.scale*2,p.scale*3,2*p.scale,j%2?LH_RED:LH_GOLD);
        }
        lh_disc(p.x,p.y,10*p.scale,0xffffef66);
    } else {
        lh_disc(p.x,p.y-.8f,7.7f,LH_INK);
        lh_disc(p.x,p.y,7.45f,LH_GOLD);
        for(int k=4;k>0;--k) lh_disc(p.x,p.y,7*k*.25f,k%2?LH_RED:LH_WHITE);
        lh_disc(p.x-3,p.y+4,1,0xffffffbd);
    }
    HSD_StateInvalidate(-1);
}

static void lh_course(HSD_GObj* obj, intptr_t pass)
{
    if (pass || !rest_hooks.target) return;
    lh_begin();
    MtxPtr camera=HSD_CObjGetViewingMtxPtrDirect(HSD_CObjGetCurrent());
    GXLoadPosMtxImm(camera,0);
    /* Keep the atmosphere behind the fighters and the Hearts. */
    GXSetZMode(1,GX_LEQUAL,0);
    lh_sky(mu_replay_frame_index()+123);
    GXSetZMode(0,GX_ALWAYS,0);
    RestPose gate;
    rest_hooks.gate(&gate);
    lh_anchor(2,camera,gate.x,48);
    for(int i=0;i<rest_scene.hearts;++i) {
        float x=rest_scene.x[i];
        lh_anchor(i,camera,x,rest_scene.height+12);
        RestPose heart,heal;
        rest_hooks.pose(i,&heart);
        rest_hooks.pose(i+3,&heal);
        if(heart.visible) {
            u32 color=i?LH_MINT:LH_GOLD;
            lh_box(x-7,1,14,.6f,0,color);
            lh_box(x-4,1,8,heart.y-1,heart.x-x,0xffdf711a);
            for(int j=0;j<6;++j) {
                float t=((int)gate.angle+j*15)%90/90.f;
                lh_disc(x+(heart.x-x)*t+(1-t)*(j%2?4:-4),t*heart.y,.44f,color);
            }
        }
        if(heal.visible) {
            float t=heal.scale;
            for(int j=0;j<12;++j) {
                float u=t*(1.1f+j%4*.24f);
                float a=heal.x+(j%2?1:-1)*(2+j%5)*2*t;
                float b=heal.y+6+u*14;
                float r=1.9f*(1-t);
                lh_box(a-r,b-r*.2f,2*r,r*.4f,0,LH_MINT);
                lh_box(a-r*.2f,b-r,r*.4f,2*r,0,LH_WHITE);
            }
        }
    }
    if (gate.visible) {
        float x=gate.x, y=gate.y;
        float width=7+gate.scale*4;
        lh_box(x-width,y,width*2,42,0,0xffdf7119);
        lh_box(x-width,y,1,42,0,0xffcf5977);
        lh_box(x+width,y,1,42,0,0xffcf5977);
        lh_box(x-3,y,6,42,0,0xffffd929);
        lh_box(x-8,y,16,1,0,LH_GOLD);
        for(int i=0;i<12;++i) {
            int t=((int)gate.angle+i*23)%90;
            lh_disc(x-6+(i*7)%13,y+t*.45f,.35f+gate.scale*.46f,i%2?LH_WHITE:LH_GOLD);
        }
    } else {
        lh_box(gate.x-8,gate.y,16,1.5f,0,LH_RED);
    }
    HSD_StateInvalidate(-1);
}

static void lh_heart(float x,float y,float r)
{
    lh_disc(x-r*.45f,y,r*.59f,LH_RED);
    lh_disc(x+r*.45f,y,r*.59f,LH_RED);
    GXBegin(GX_TRIANGLES,GX_VTXFMT0,3);
    lh_vertex(x-r,y+.2f*r,LH_RED,.5f,.97f);
    lh_vertex(x+r,y+.2f*r,LH_RED,.5f,.97f);
    lh_vertex(x,y+1.28f*r,LH_RED,.5f,.97f);
    GXEnd();
    lh_disc(x-.55f*r,y-.19f*r,.16f*r,LH_WHITE);
}

#include <melee/gm/gmscene.h>
#include <melee/gm/gmvs.h>
#include <melee/gm/types.h>

void last_heart_frame(void)
{
    if (!rest_hooks.page) return;
    CampaignPage p={0};
    if (gm_GetDbPauseFlag(1)) p.paused=gmVs_GetSceneState()->pauser+1;
    rest_hooks.page(&p);
    if (p.reset_roster) {
        extern void last_heart_clear_pick(void);
        last_heart_clear_pick();
    }
    if (!p.kind) return;
    Mtx44 proj;
    Mtx matrix;
    MTXOrtho(proj,0,480,0,640,0,100);
    MTXIdentity(matrix);
    GXSetViewport(0,0,640,480,0,1);
    GXSetScissor(0,0,640,480);
    GXSetProjection(proj,GX_ORTHOGRAPHIC);
    GXLoadPosMtxImm(matrix,0);
    lh_begin();
    if (p.cue>=1 && p.cue<=3) {
        static const int sounds[]={0,2,1,0};
        lbAudioAx_80024030(sounds[p.cue]);
    }
    int phase=p.age%60;
    float pulse=(phase<30?phase:60-phase)/30.f;
    if(p.kind==LH_TROPHY || p.kind==LH_CAREER || p.kind==LH_MAP) {
        lh_box(0,0,640,480,0,LH_INK);
        for(int k=0;k<10;++k) lh_box(270+k*32,0,17,480,220,0x243f6435);
        lh_box(0,0,640,55,0,LH_BLUE);
        lh_box(0,53,640,2,0,LH_GOLD);
        lh_text(320,28,24,570,LH_WHITE,p.text[0]);
        if(p.kind==LH_TROPHY) {
            lh_disc(320,203,142,0x1b3357aa);
            lh_disc(320,203,116,0x28446aaa);
            lh_box(207,335,214,12,12,LH_BLUE);
            lh_box(218,335,204,3,3,LH_GOLD);
            lh_model(p.mesh[0],0,320,208,p.zoom?270:218);
            lh_text(102,150,23,154,LH_WHITE,p.text[1]);
            lh_text(533,150,18,152,LH_GOLD,p.text[3]);
            lh_text(320,366,15,500,LH_MINT,p.text[2]);
            for(int i=0;i<26;++i) {
                int hot=i==p.cursor;
                float x=45+i*22;
                lh_box(x,hot?389:395,16,hot?26:14,3,hot?LH_WHITE:p.goal&(1<<i)?LH_GOLD:LH_BLUE);
                if(hot) lh_box(x-2,418,20,3,0,LH_RED);
            }
        } else if(p.kind==LH_CAREER) {
            int rows=p.section==1?9:p.section==2?5:p.section==3?6:7;
            int step=p.section==1?36:46;
            for(int i=0;i<rows && p.text[1+i][0];++i) {
                float y=74+i*step;
                int earned=p.goal&(1<<i);
                lh_box(33,y,565,step-4,9,LH_BLUE);
                if(p.section==1) {
                    lh_disc(64,y+16,10,earned?LH_GOLD:LH_INK);
                    lh_disc(64,y+16,6,earned?LH_WHITE:LH_BLUE);
                }
                lh_text(p.section==1?335:320,y+step/2-2,p.section==1?15:17,497,
                    earned?LH_GOLD:p.section==1?LH_DIM:LH_WHITE,p.text[1+i]);
            }
            lh_text(320,415,15,540,LH_MINT,p.text[16]);
        } else {
            lh_text(320,76,19,568,LH_GOLD,p.text[1]);
            if(!p.rows) {
                lh_text(320,164,30,552,LH_DIM,p.text[2]);
                lh_text(320,221,18,550,LH_WHITE,p.text[3]);
            }
            for(int i=0;i<p.rows;++i) {
                float x=p.rows==1?320:167+306*i;
                float w=p.rows==1?560:292;
                int k=2+i*5;
                lh_box(x-w/2,99,w,203,4,0x122342ee);
                lh_text(x,115,16,w-12,i?LH_MINT:LH_GOLD,p.text[k]);
                int n=p.rows==1?p.players:1;
                for(int j=0;j<n;++j) {
                    int slot=i+j;
                    lh_model(p.mesh[slot],slot,x+(j-(n-1)*.5f)*136,167,78);
                }
                lh_text(x,222,16,w-15,LH_WHITE,p.text[k+1]);
                lh_text(x,243,14,w-15,LH_DIM,p.text[k+2]);
                lh_text(x,265,14,w-15,LH_MINT,p.text[k+3]);
                lh_text(x,286,14,w-15,LH_GOLD,p.text[k+4]);
            }
            float step=p.total>1?548.f/(p.total-1):0;
            for(int i=0;i<p.total;++i) {
                float x=p.total>1?46+step*i:320;
                unsigned bit=1u<<i;
                int hot=i+1==p.cursor;
                u32 color=i+1<p.count?LH_MINT:i+1==p.count?LH_GOLD:p.revealed&bit?LH_DIM:0x365078ff;
                if(i+1<p.total) lh_box(x,349,step,3,0,LH_BLUE);
                if(p.forks&bit) {
                    lh_box(x-1,334,3,32,0,LH_BLUE);
                    lh_disc(x,334,6,p.path_b&bit?LH_BLUE:LH_GOLD);
                    lh_disc(x,366,6,p.path_a&bit?LH_BLUE:LH_MINT);
                    if(p.goal&bit) {
                        lh_box(x-2,358,4,16,0,LH_GOLD);
                        lh_box(x-8,364,16,4,0,LH_GOLD);
                    }
                }
                char number[3]={(char)('0'+(i+1)/10),(char)('0'+(i+1)%10),0};
                int known=(p.revealed&bit) || i+1==p.total;
                if(hot) lh_disc(x,350,12,LH_RED);
                lh_disc(x,350,9,color);
                lh_text(x,350,11,15,known && (p.revealed&bit)?LH_INK:LH_WHITE,
                        known?number+(i<9):"?");
            }
            lh_text(320,404,16,543,LH_DIM,p.text[16]);
        }
        lh_box(0,432,640,48,0,0x030a1dcb);
        lh_text(320,455,16,580,LH_GOLD,p.text[17]);
    } else if(p.kind==LH_LOAD) {
        lh_box(0,0,640,480,0,LH_INK);
        for(int k=0;k<9;++k) lh_box(247+k*32,0,19,480,230,0x243f6435);
        lh_text(320,69,20,548,LH_DIM,p.text[0]);
        lh_box(-40,115,720,95,35,LH_BLUE);
        lh_box(0,207,640,3,0,LH_GOLD);
        lh_heart(89,160,17+2*pulse);
        lh_text(340,165,38,414,LH_GOLD,p.text[1]);
        lh_text(320,252,26,566,LH_WHITE,p.text[2]);
        lh_text(320,297,19,552,LH_MINT,p.text[3]);
        lh_text(320,340,16,572,LH_DIM,p.text[4]);
        lh_text(320,396,18,566,LH_WHITE,p.text[5]);
        lh_box(200+190*pulse,439,50,4,4,LH_GOLD);
    } else if(p.kind==LH_REST) {
        /* The port reserves the upper left for ping on paired seats. */
        int pad=p.section?81:0;
        lh_box(7+pad,5,617-pad,44,8,0x071127eb);
        lh_box(7+pad,48,617-pad,2,0,LH_GOLD);
        lh_heart(31+pad,23,9);
        lh_text(54+pad,24,19,24,LH_WHITE,p.text[0]);
        lh_text(128+pad,25,14,108,LH_MINT,p.text[1]);
        lh_text(pad?313:246,25,14,pad?85:104,LH_GOLD,p.text[2]);
        lh_text(pad?431:405,17,14,pad?142:196,LH_WHITE,p.text[3]);
        lh_text(pad?431:405,36,12,pad?142:196,LH_DIM,p.text[4]);
        lh_text(561,26,14,104,LH_WHITE,p.text[5]);
        if(*p.text[6]) {
            lh_box(165,50,302,22,5,0x071127da);
            lh_text(318,61,12,285,LH_GOLD,p.text[6]);
        }
        if(*p.text[7]) {
            lh_box(126,73,382,19,3,0x071127da);
            lh_text(320,82,12,365,LH_MINT,p.text[7]);
        }
        for(int i=0;i<3;++i) {
            float x=lh_x[i],y=lh_y[i];
            if(!p.text[8+i][0] || (i<2 && (x<0 || x>640))) continue;
            int hot=p.goal&(1<<i);
            int label=8+i;
            if(i==2 && (x<64 || x>576)) {
                label=x<64?15:14;
                y=64;
            }
            if(x<64) x=64;
            if(x>576) x=576;
            if(label<14 && y<110) y=110;
            if(y>350) y=350;
            lh_box(x-60,y-12,115,24,5,hot?LH_GOLD:0x071127ee);
            lh_text(x,y,14,108,hot?LH_INK:i==2?LH_GOLD:LH_WHITE,p.text[label]);
        }
        /* Reserve the lower left for the game's two live damage counters. */
        int row=0;
        for(int i=13;i>=11;--i) if(p.text[i][0]) {
            float y=438-26*row++;
            lh_box(394,y-12,225,24,5,i==11?LH_RED:LH_INK);
            lh_text(509,y,15,212,i==12?LH_GOLD:LH_WHITE,p.text[i]);
        }
    } else if(p.kind==LH_GUIDE) {
        lh_box(0,0,640,480,0,LH_INK);
        lh_box(0,0,640,55,0,LH_BLUE);
        lh_box(0,53,640,2,0,LH_GOLD);
        lh_text(320,28,24,560,LH_WHITE,p.text[0]);
        if(p.section==1) {
            for(int i=0;i<p.players;++i) {
                float x=p.players==1?320:170+i*300;
                int k=1+4*i;
                u32 accent=i?LH_GOLD:LH_MINT;
                lh_box(x-148,79,284,222,9,LH_BLUE);
                lh_text(x,107,23,248,accent,p.text[k]);
                lh_text(x,142,16,248,LH_WHITE,p.text[k+1]);
                lh_text(x,182,13,246,LH_DIM,"LAST FIGHT");
                lh_text(x,209,16,254,LH_WHITE,p.text[k+2]);
                lh_text(x,247,13,246,LH_DIM,"RUN TOTAL");
                lh_text(x,272,16,254,LH_WHITE,p.text[k+3]);
            }
            for(int i=0;i<3;++i) lh_text(320,328+36*i,17,558,i?LH_MINT:LH_GOLD,p.text[9+i]);
        } else if(p.section==2) {
            lh_disc(151,190,104,0x193359ff);
            lh_model(p.mesh[0],0,151,190,189);
            lh_text(431,114,26,302,LH_WHITE,p.text[1]);
            lh_text(431,156,16,307,LH_GOLD,p.text[2]);
            lh_text(431,203,16,314,LH_WHITE,p.text[3]);
            lh_text(431,251,14,304,LH_MINT,p.text[4]);
            lh_text(320,321,16,565,LH_WHITE,p.text[5]);
            lh_text(320,352,16,565,LH_MINT,p.text[6]);
            for(int i=0;i<p.total;++i) {
                float x=56+528.f*i/(p.total-1);
                if(i==p.cursor) lh_disc(x,398,11,LH_RED);
                lh_disc(x,398,7,p.goal&(1<<i)?LH_GOLD:i==p.cursor?LH_WHITE:LH_BLUE);
            }
        } else {
            for(int i=0;i<13;++i) {
                float y=82+i*24;
                if(*p.text[i+1]) {
                    lh_box(66,y-11,500,22,5,LH_BLUE);
                    lh_text(320,y,15,465,LH_WHITE,p.text[i+1]);
                }
            }
            lh_text(320,406,16,552,LH_MINT,p.text[15]);
        }
        lh_text(320,451,16,580,LH_GOLD,p.text[17]);
    } else if(p.kind==LH_CHOICE) {
        lh_box(0,0,640,480,0,LH_INK);
        lh_text(320,35,27,546,LH_WHITE,p.text[0]);
        lh_text(320,69,15,581,LH_GOLD,p.text[1]);
        float step=p.rows==2?135:54;
        for(int i=0;i<p.rows;++i) {
            float y=91+i*step;
            int hot=p.cursor==i || p.goal==i;
            u32 tone=p.total&(1<<i)?LH_RED:LH_GOLD;
            lh_box(28,y,568,step-5,9,hot?LH_BLUE:0x122342ff);
            if(hot) lh_box(23,y,5,step-5,9,tone);
            if(p.cursor==i) lh_text(71,y+15,13,62,LH_WHITE,p.count&1?"P1 OK":"P1");
            if(p.goal==i) lh_text(71,y+35,13,62,LH_MINT,p.count&2?"P2 OK":"P2");
            int item=i<3 && p.goods[i];
            if(item) lh_model(p.mesh[i],i,138,y+(p.rows==2?61:24),p.rows==2?84:46);
            lh_text(item?385:343,y+(item && p.rows==2?39:14),17,item?380:440,hot?tone:LH_WHITE,p.text[2+i*2]);
            lh_text(item?385:343,y+(item && p.rows==2?76:36),14,item?396:465,LH_DIM,p.text[3+i*2]);
            if(p.rows==2) {
                lh_text(320,y+69,15,502,LH_GOLD,p.text[12+i]);
                lh_text(320,y+99,14,507,LH_MINT,p.text[14+i]);
            }
        }
        lh_text(320,385,16,576,LH_GOLD,p.text[16]);
        lh_text(320,420,14,586,LH_WHITE,p.text[17]);
        lh_text(320,450,14,576,LH_DIM,p.text[18]);
    } else if(p.kind==LH_SELECT) {
        lh_box(179,33,461,36,8,LH_INK);
        lh_box(179,67,461,2,0,p.goal?LH_GOLD:LH_MINT);
        lh_text(230,51,14,88,LH_GOLD,p.text[0]);
        lh_text(384,51,15,193,LH_WHITE,p.text[1]);
        lh_text(561,51,14,122,LH_MINT,p.text[2]);
        /* The persistent roster keeps two doors even when P1 is alone. */
        if(p.section && p.players==1) {
            lh_box(0,33,180,36,0,LH_INK);
            lh_text(90,51,16,148,LH_GOLD,"SOLO");
            lh_box(178,257,145,198,0,LH_INK);
        }
        float left=p.players==1?(p.section?178:212):323, w=611-left, mid=left+w/2;
        lh_box(left,257,w,165,0,LH_INK);
        lh_box(left,257,w,2,0,LH_DIM);
        for(int i=0;i<p.players;++i) {
            float y=262+27*i;
            lh_box(left+5,y,w*.36f,22,6,i?LH_GOLD:LH_RED);
            lh_text(left+w*.20f,y+11,14,w*.32f,LH_INK,p.text[3+i*2]);
            lh_text(left+w*.69f,y+11,14,w*.55f,LH_WHITE,p.text[4+i*2]);
        }
        float y=p.players==1?296:317;
        lh_box(left+4,y,w-15,27,7,p.cursor?LH_GOLD:LH_BLUE);
        lh_text(mid,y+14,15,w-22,p.cursor?LH_INK:LH_WHITE,p.text[7]);
        lh_text(mid,359,13,w-15,LH_WHITE,p.text[8]);
        lh_text(mid,381,13,w-15,LH_MINT,p.text[9]);
        lh_text(mid,405,13,w-15,LH_DIM,p.text[10]);
    } else if(p.kind==LH_RECAP) {
        lh_box(0,0,640,480,0,LH_INK);
        lh_text(320,27,22,570,LH_GOLD,p.text[0]);
        lh_text(320,57,16,570,LH_WHITE,p.text[1]);
        for(int i=0;i<p.players;++i) {
            float x=p.players==1?320:170+300*i;
            lh_text(x,87,16,270,LH_MINT,p.text[2+2*i]);
            lh_text(x,109,13,278,LH_DIM,p.text[3+2*i]);
        }
        lh_text(320,133,13,580,LH_GOLD,p.text[15]);
        for(int i=0;i<7 && *p.text[8+i];++i) {
            lh_box(22,152+34*i,590,31,7,LH_BLUE);
            lh_text(320,168+34*i,14,564,LH_WHITE,p.text[8+i]);
        }
        lh_text(320,411,14,564,LH_MINT,p.text[6]);
        lh_text(320,450,16,564,LH_GOLD,p.text[7]);
    } else if (p.kind==LH_FIGHT) {
        int pad=*p.text[8]?21:0;
        lh_box(9,9+pad,157,40,7,0x071127e8);
        lh_box(9,47+pad,157,2,0,LH_GOLD);
        lh_heart(31,25+pad,10);
        lh_text(54,28+pad,19,23,LH_WHITE,p.text[0]);
        lh_text(115,26+pad,14,90,LH_GOLD,p.text[1]);
        for(int i=0;i<p.total;++i)
            lh_box(76+i*81.f/p.total,38+pad,72.f/p.total,3,1,i<p.count?LH_GOLD:LH_BLUE);
        if (*p.text[4]) {
            lh_box(9,49+pad,131,19,4,0x071127d8);
            lh_text(76,58+pad,11,119,LH_WHITE,p.text[4]);
        }
        if (*p.text[2]) {
            lh_box(459,9,164,44,8,0x071127e8);
            lh_text(546,22,14,150,p.goal<0?LH_RED:p.goal?LH_MINT:LH_GOLD,p.text[2]);
            lh_text(544,40,12,150,LH_WHITE,p.text[3]);
        }
        if(*p.text[5] && p.age<150) {
            lh_box(183,4,266,19,5,0x071127e8);
            lh_text(318,14,13,252,LH_GOLD,p.text[5]);
        }
        if(*p.text[6]) {
            lh_box(190,69,250,21,5,0x071127e8);
            lh_text(318,80,14,228,LH_GOLD,p.text[6]);
        }
        if(*p.text[7]) {
            lh_box(12,70+pad,164,22,4,0x071127df);
            lh_text(95,81+pad,12,152,LH_MINT,p.text[7]);
        }
        if(*p.text[8]) {
            lh_box(392,55,233,18,3,0x071127d9);
            lh_text(510,64,11,220,p.section==2?LH_RED:p.section?LH_GOLD:LH_MINT,p.text[8]);
        }
    } else if (p.kind==LH_RULES || p.kind==LH_MAIN) {
        int front=p.kind==LH_MAIN;
        /* Render-only easing. Selection and button edges stay immediate. */
        static int last_age, flash, drift;
        static float focus[5];
        if(!p.age || p.age<last_age) {
            for(int i=0;i<5;++i) focus[i]=0;
            flash=0;
        }
        last_age=p.age;
        drift=(drift+1)%384;
        if(p.cue==2 || p.cue==-2) flash=8;
        else if(flash>0) --flash;
        float enter=front && p.age<10?(10-p.age)*.1f:0;
        float top=front?107:211, step=front?52:36;
        lh_box(-10,front?0:126,670,front?480:354,0,front?LH_INK:0x061124fa);
        if (!front) {
            /* Cover the Arena rule header while the campaign edits the draft. */
            lh_box(174,32,466,38,7,LH_INK);
            lh_box(174,68,466,2,0,LH_MINT);
            lh_text(391,51,16,399,LH_WHITE,p.text[14]);
        } else {
            for(int k=-2;k<10;++k)
                lh_box(299+k*32+drift/12.f,0,21,480,230,0x243f641c);
            for(int k=0;k<4;++k)
                lh_box(637-((drift+96*k)%384)*2,0,2,480,230,0x4bbbc612);
            lh_box(-10,0,670,62,0,0x182e52ac);
            lh_box(-10,433,670,47,0,0x030a1dcb);
        }
        lh_box(0,top-43,640,2,0,LH_GOLD);
        if(front) lh_heart(135,34,16);
        lh_text(320,top-66,front?32:20,400,LH_WHITE,p.text[0]);
        lh_text(320,top-24,14,530,LH_GOLD,p.text[1]);
        if(front && p.section==20) {
            lh_text(320,119,29,294,LH_MINT,p.text[2]);
            for(int i=0;i<36;++i) {
                float x=132+(i%6)*63,y=148+(i/6)*36;
                int hot=p.cursor==i && p.count<4;
                char key[]={"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[i],0};
                lh_box(x,y,57,32,5,hot?LH_GOLD:LH_BLUE);
                lh_text(x+31,y+16,18,47,hot?LH_INK:LH_WHITE,key);
            }
        } else if(front && p.section==22) {
            for(int i=0;i<65;++i) {
                float x=61+(i%13)*40,y=116+(i/13)*51;
                int hot=p.cursor==i;
                char key[]={"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_."[i],0};
                lh_box(x,y,38,47,3,hot?LH_GOLD:LH_BLUE);
                lh_text(x+20,y+23,21,34,hot?LH_INK:LH_WHITE,key);
            }
        } else if(front && p.section==21) {
            lh_text(320,148,46,490,LH_WHITE,p.text[2]);
            lh_text(320,191,17,548,LH_DIM,p.text[3]);
            lh_text(320,218,13,567,LH_MINT,p.text[6]);
            for(int i=0;i<2;++i) {
                float x=185+i*270;
                int ready=p.goal&(1<<i);
                lh_box(x-126,245,240,97,12,LH_BLUE);
                lh_box(x-126,338,240,4,1,ready?LH_MINT:LH_GOLD);
                lh_text(x,273,17,210,LH_WHITE,p.text[4+i]);
                lh_text(x,310,22,222,ready?LH_MINT:LH_GOLD,ready?"READY":"WAITING");
            }
        }
        for(int i=0;i<p.rows;++i) {
            int hot=i==p.cursor;
            float x=hot?92:80,y=top+i*step;
            if(front && i<5) {
                focus[i]+=(hot-focus[i])*.34f;
                x=80+12*focus[i]-(23+i*6)*enter*enter;
                if(hot) x+=flash*.8f;
            }
            lh_box(x,y,458,step-4,9,hot?LH_GOLD:LH_BLUE);
            if(hot) {
                lh_box(x-11-4*pulse,y,7,step-4,9,LH_RED);
                if(front && flash) lh_box(x,y,458,step-4,9,0xffffff00u+flash*17);
            }
            int full=!p.text[3+i*2][0];
            lh_text(x+(full?233:122),y+step/2-2,front?20:16,full?410:218,hot?LH_INK:LH_WHITE,p.text[2+i*2]);
            lh_text(x+345,y+step/2-2,front?20:16,202,hot?LH_INK:LH_MINT,p.text[3+i*2]);
        }
        if(front && p.rows<=3 && p.section==11) {
            lh_text(320,300,16,550,LH_WHITE,p.text[12]);
            lh_text(320,331,16,550,LH_MINT,p.text[13]);
        }
        lh_text(320,389,14,568,LH_DIM,p.text[15]);
        lh_text(320,412,14,568,LH_DIM,p.text[16]);
        lh_text(320,450,16,564,LH_GOLD,p.text[17]);
    } else {
        u32 accent=p.kind==LH_WIN?LH_GOLD:p.kind==LH_OVER?LH_RED:LH_MINT;
        lh_box(-10,0,670,480,0,LH_INK);
        lh_box(-80,102,720,175,64,p.kind==LH_WIN?LH_BLUE:0x271b38ff);
        if(p.kind!=LH_WIN) {
            for(int j=0;j<2;++j) {
                float x=p.players==1?320:180+j*280;
                if(j>=p.players) break;
                for(int k=0;k<7;++k) {
                    float w=41+8*k;
                    lh_box(x-w,103,2*w,137,0,(p.count&(1<<j))?0x54ebc607:0xb6559508);
                }
            }
            for(int j=0;j<34;++j) {
                float y=106+(j*41+p.age)%129;
                lh_box((j*79+phase/6)%640,y,2,3,1,0xff998477);
            }
        }
        if(p.kind==LH_WIN) {
            for(int i=0;i<48;++i) {
                float y=104+(i*37+p.age*(i%2+1))%144;
                lh_box((i*131+i*i*11+phase/5)%640,y,3,5,2,i%3?0xffcf5999:0x71efe3aa);
            }
        }
        lh_box(0,100,640,3,0,accent);
        lh_text(320,23,15,570,LH_DIM,p.text[0]);
        lh_text(320,65,42,560,accent,p.text[1]);
        for(int i=0;i<p.players;++i) {
            float x=p.players==1?320:180+i*280;
            if (p.mesh[i]) {
                float scale=p.age<42?142-p.age*.42f:124;
                lh_box(x-78,237,148,5,8,p.kind==LH_WIN?LH_GOLD:p.count&(1<<i)?LH_MINT:LH_RED);
                lh_model(p.mesh[i],i,x,174,scale);
            } else if (p.poses[i]) {
                GXTexObj model;
                memcpy(lh_images[i],p.poses[i],sizeof lh_images[i]);
                GXInitTexObj(&model,lh_images[i],160,160,GX_TF_RGBA8,GX_CLAMP,GX_CLAMP,0);
                GXInitTexObjLOD(&model,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
                GXLoadTexObj(&model,GX_TEXMAP0);
                GXBegin(GX_QUADS,GX_VTXFMT0,4);
                lh_vertex(x-70,104,LH_WHITE,0,0);
                lh_vertex(x+70,104,LH_WHITE,1,0);
                lh_vertex(x+70,244,LH_WHITE,1,1);
                lh_vertex(x-70,244,LH_WHITE,0,1);
                GXEnd();
                lh_begin();
            } else lh_heart(x,172,19);
            lh_text(x,259,19,248,LH_WHITE,p.text[2+i]);
            lh_text(x,297,15,245,LH_DIM,p.text[4+i]);
        }
        lh_text(320,328,16,566,LH_GOLD,p.text[6]);
        lh_text(320,354,14,570,LH_WHITE,p.text[7]);
        lh_box(76,377,480,48,10,accent);
        lh_text(320,401,21,458,LH_INK,p.text[8]);
        lh_text(320,449,15,580,LH_WHITE,p.text[9]);
    }
    /* Leave the first playable frame and live stage completely clear. */
    if(p.age<10 && (p.kind==LH_LOAD || (p.kind>=LH_WIN && p.kind<=LH_OVER))) {
        float edge=650-78*p.age;
        lh_box(edge-800,0,800,480,65,LH_INK);
        lh_box(edge,0,8,480,65,LH_GOLD);
    }
    HSD_StateInvalidate(-1);
}
