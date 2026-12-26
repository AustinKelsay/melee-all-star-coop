/* Private build only. The campaign is rendered into the same EFB as Melee.
 * Stage draws use the live camera. Menus run after the last scene camera. */
#include <dolphin/gx.h>
#include <melee/lb/lbaudio_ax.h>
#include <dolphin/mtx.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/state.h>
#include "campaign_font.inc"
#include <string.h>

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
    GXInitTexObj(&font,letters,512,256,GX_TF_IA4,GX_CLAMP,GX_CLAMP,0);
    GXInitTexObjLOD(&font,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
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
    float sy=size/26, sx=width*sy>limit ? limit/width : sy;
    x-=width*sx/2;
    y-=20*sy;
    GXBegin(GX_QUADS,GX_VTXFMT0,n*4);
    for (const unsigned char* p=(const unsigned char*)label; *p; ++p) {
        if (*p<32 || *p>=127) continue;
        int k=*p-32;
        float s=(k%16)*32.f/512, t=(k/16)*40.f/256;
        float l=x-2*sx,r=l+32*sx,b=y+40*sy;
        lh_vertex(l,y,color,s,t);
        lh_vertex(r,y,color,s+32.f/512,t);
        lh_vertex(r,b,color,s+32.f/512,t+40.f/256);
        lh_vertex(l,b,color,s,t+40.f/256);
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

static void lh_course(HSD_GObj* obj, intptr_t pass)
{
    if (pass || !rest_hooks.target) return;
    lh_begin();
    GXLoadPosMtxImm(HSD_CObjGetViewingMtxPtrDirect(HSD_CObjGetCurrent()),0);
    RestPose gate;
    rest_hooks.gate(&gate);
    if (gate.visible) {
        float x=gate.x, y=gate.y;
        lh_box(x-7,y,14,42,0,0xffdf7119);
        lh_box(x-3,y,6,42,0,0xffffd929);
        lh_box(x-8,y,16,1,0,LH_GOLD);
        for(int i=0;i<12;++i) {
            int t=((int)gate.angle+i*23)%90;
            lh_disc(x-6+(i*7)%13,y+t*.45f,.35f+gate.scale*.46f,i%2?LH_WHITE:LH_GOLD);
        }
    } else {
        lh_box(gate.x-8,gate.y,16,1.5f,0,LH_RED);
    }
    for(int i=0;rest_scene.targets && i<5;++i) {
        RestPose p;
        rest_hooks.target(i,&p);
        if(!p.visible) continue;
        float r=7*p.scale;
        lh_disc(p.x,p.y,r*1.1f,LH_INK);
        for(int k=4;k>0;--k)
            lh_disc(p.x,p.y,r*k/4,k%2?LH_RED:LH_WHITE);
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

void last_heart_frame(void)
{
    if (!rest_hooks.page) return;
    CampaignPage p={0};
    rest_hooks.page(&p);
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
    if(p.kind==LH_LOAD) {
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
            lh_text(343,y+14,17,440,hot?tone:LH_WHITE,p.text[2+i*2]);
            lh_text(343,y+36,13,465,LH_DIM,p.text[3+i*2]);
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
        float left=p.players==1?212:323, w=611-left, mid=left+w/2;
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
        float top=front?107:211, step=front?52:36;
        lh_box(-10,front?0:126,670,front?480:354,0,front?LH_INK:0x061124fa);
        if (!front) {
            /* Cover the Arena rule header while the campaign edits the draft. */
            lh_box(174,32,466,38,7,LH_INK);
            lh_box(174,68,466,2,0,LH_MINT);
            lh_text(391,51,16,399,LH_WHITE,p.text[14]);
        } else {
            for(int k=0;k<8;++k)
                lh_box(299+k*32,0,21,480,230,0x243f641c);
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
            lh_box(x,y,458,step-4,9,hot?LH_GOLD:LH_BLUE);
            if(hot) lh_box(x-11-4*pulse,y,7,step-4,9,LH_RED);
            int full=!p.text[3+i*2][0];
            lh_text(x+(full?233:122),y+step/2-2,front?20:16,full?410:218,hot?LH_INK:LH_WHITE,p.text[2+i*2]);
            lh_text(x+345,y+step/2-2,front?20:16,202,hot?LH_INK:LH_MINT,p.text[3+i*2]);
        }
        lh_text(320,389,14,568,LH_DIM,p.text[15]);
        lh_text(320,412,14,568,LH_DIM,p.text[16]);
        lh_text(320,450,16,564,LH_GOLD,p.text[17]);
    } else {
        u32 accent=p.kind==LH_WIN?LH_GOLD:p.kind==LH_OVER?LH_RED:LH_MINT;
        lh_box(-10,0,670,480,0,LH_INK);
        lh_box(-80,102,720,175,64,LH_BLUE);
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
            if (p.poses[i]) {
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
    if(p.age<10 && (p.kind==LH_LOAD || p.kind==LH_MAIN || p.kind>=LH_WIN)) {
        float edge=650-78*p.age;
        lh_box(edge-800,0,800,480,65,LH_INK);
        lh_box(edge,0,8,480,65,LH_GOLD);
    }
    HSD_StateInvalidate(-1);
}
