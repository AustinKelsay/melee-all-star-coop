/* Private build only. The campaign is rendered into the same EFB as Melee.
 * Stage draws use the live camera. Menus run after the last scene camera. */
#include <dolphin/gx.h>
#include <melee/lb/lbaudio_ax.h>
#include <melee/gm/gm_1A3F.h>
#include <dolphin/mtx.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/state.h>
#include "campaign_font.inc"
#include <string.h>
#include <math.h>

/* GX accepts only addresses in the loaded game image. The host worker
 * supplies immutable source pixels, never a texture address. */
static u8 lh_images[2*160*160*4] __attribute__((aligned(32)));

#define LH_INK 0x091328ffu
#define LH_BLUE 0x182e52ffu
#define LH_RED 0xea3458ffu
#define LH_GOLD 0xffcf59ffu
#define LH_MINT 0x71efe3ffu
#define LH_WHITE 0xfff9eaffu
#define LH_DIM 0xb1cae6ffu

/* The perspective renderer opens the world horizontally. Match that
 * projection on the orthographic layer and keep the authored grid centred. */
static float lh_pad;
static float lh_span(void) { return 640+2*lh_pad; }
static float lh_room(void) { return lh_pad>152?152:lh_pad; }

static float lh_arrive(int age,int frames)
{
    if(age>=frames) return 1;
    if(age<=0) return 0;
    float t=1-(float)age/frames;
    return 1-t*t*t;
}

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

static void lh_type(float x,float y,float size,float limit,u32 color,const char* label,float slant,float align)
{
    int width=0, n=0;
    for (const unsigned char* p=(const unsigned char*)label; *p; ++p)
        if (*p>=32 && *p<127) { width+=advances[*p-32]; ++n; }
    if (!width) return;
    float sy=size/LH_EM, sx=width*sy>limit ? limit/width : sy;
    x-=width*sx*align;
    float top=slant*size*.65f, bottom=top-slant*(LH_CELL-4)*sy;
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
        lh_vertex(l+top,y,color,s,t);
        lh_vertex(r+top,y,color,s+uv,t);
        lh_vertex(r+bottom,b,color,s+uv,t+uv);
        lh_vertex(l+bottom,b,color,s,t+uv);
        x+=advances[k]*sx;
    }
    GXEnd();
}

static void lh_text(float x,float y,float size,float limit,u32 color,const char* label)
{
    lh_type(x,y,size,limit,color,label,0,.5f);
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

/* Local tiled photographs share the two result-pose buffers. Pages never
 * use both kinds of image in the same frame. */
static void lh_photo(const void* pixels,int slot,int w,int h,float x,float y,float width,float height,
                     float s,float t,float u,float v,u32 color)
{
    if(!pixels) return;
    unsigned off=slot*160*160*4,bytes=w*h*4;
    if(off+bytes>sizeof lh_images) return;
    GXTexObj tex;
    memcpy(lh_images+off,pixels,bytes);
    GXInitTexObj(&tex,lh_images+off,w,h,GX_TF_RGBA8,GX_CLAMP,GX_CLAMP,0);
    GXInitTexObjLOD(&tex,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
    GXLoadTexObj(&tex,GX_TEXMAP0);
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    lh_vertex(x,y,color,s,t); lh_vertex(x+width,y,color,u,t);
    lh_vertex(x+width,y+height,color,u,v); lh_vertex(x,y+height,color,s,v);
    GXEnd();
    lh_begin();
}

/* All models on a page have the same atlas size. The staging area can
 * fit four 220² lineups, two 320 × 304 closeups, or one 512 × 384 trophy. */
static u8 lh_surface[3*256*256*4] __attribute__((aligned(32)));

static void lh_model(const LHMesh* mesh,int slot,float x,float y,float size)
{
    if(!mesh) {
        lh_disc(x,y,5,LH_GOLD);
        return;
    }
    GXTexObj texture;
    unsigned bytes=4u*mesh->width*mesh->height;
    if(slot<0 || slot>=4 || !mesh->width || !mesh->height ||
       mesh->width>512 || mesh->height>384 || (slot+1)*bytes>sizeof lh_surface) return;
    u8* dest=lh_surface+slot*bytes;
    memcpy(dest,mesh->atlas,bytes);
    GXInitTexObj(&texture,dest,mesh->width,mesh->height,GX_TF_RGBA8,GX_CLAMP,GX_CLAMP,0);
    GXInitTexObjLOD(&texture,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
    GXLoadTexObj(&texture,GX_TEXMAP0);
    GXSetColorUpdate(0);
    GXSetZMode(1,GX_ALWAYS,1);
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    for(int k=0;k<4;++k) {
        GXPosition3f32(k==1 || k==2?640+lh_pad:-lh_pad,k<2?0:480,-98);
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

static void lh_glow(float,float,float,float,u32);
static void lh_orbit(float,float,float,float,float,float,u32);
static void lh_star(float,float,float,u32);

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
    /* Project two layers of drifting motes in room coordinates. No game
     * random calls or extra items are involved. */
    float clock=gate.angle/90.f;
    for(int j=0;j<38;++j) {
        float u=clock*(1+j%2)+j*.618034f;
        u-=(int)u;
        float a=u*6.2831853f;
        float r=(.18f+.1f*(j%4))*(1-cosf(a))*.5f;
        float x=(j*83%244)-122+3*sinf(a+j);
        lh_disc(x,3+u*(28+j%39),r,j%3?0xfff2b2aa:0x99fbffff);
    }
    for(int i=0;i<rest_scene.hearts;++i) {
        float x=rest_scene.x[i];
        lh_anchor(i,camera,x,rest_scene.height+12);
        RestPose heart,heal;
        rest_hooks.pose(i,&heart);
        rest_hooks.pose(i+3,&heal);
        if(heart.visible) {
            u32 color=i?LH_GOLD:LH_RED;
            lh_glow(heart.x,heart.y,12,12,(color&0xffffff00)|0x76);
            lh_orbit(x,1,8,1.5f,0,.38f,color);
            lh_box(x-7,1,14,.6f,0,color);
            lh_box(x-4,1,8,heart.y-1,heart.x-x,0xffdf711a);
            for(int j=0;j<6;++j) {
                float t=((int)gate.angle+j*15)%90/90.f;
                lh_disc(x+(heart.x-x)*t+(1-t)*(j%2?4:-4),t*heart.y,.44f,color);
            }
        }
        if(heal.visible) {
            float t=heal.scale;
            float flash=sinf(t*3.14159265f);
            lh_glow(heal.x,heal.y+7,13+9*t,18,0x57ffd000|(u32)(180*flash));
            for(int ring=0;ring<3;++ring) {
                float u=t*1.36f-ring*.18f;
                if(u<0 || u>1) continue;
                lh_orbit(heal.x,heal.y+2+u*17,5+9*u,2+u,.12f*(ring-1),.7f,
                         0xbffff000|(u32)(255*(1-u)));
            }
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
        float t=gate.angle*.06981317f;
        float width=8.5f+gate.scale*3+.45f*sinf(t);
        lh_glow(x,y+19,width*2.2f,33,0x52f8ffc0);
        lh_glow(x,y+20,width,21,0x032561d8);
        /* A deep aperture with a moving vanishing point, inset rings and
         * sparks travelling toward the rim as players approach. */
        for(int j=0;j<6;++j) {
            float depth=(gate.angle+j*15)/90.f;
            depth-=(int)depth;
            float z=.16f+.82f*depth*depth;
            float off=(1-z)*2.5f;
            lh_orbit(x+off,y+21+off,z*width,z*20,0,.16f+.28f*z,
                     0x91fff500|(u32)(46+80*sinf(depth*3.14159265f)));
        }
        for(int j=0;j<32;++j) {
            float z=clock+j*.618034f;
            z-=(int)z;
            float a=j*2.39996f+t;
            float d=.14f+.82f*z*z;
            lh_disc(x+2.5f*(1-d)+cosf(a)*width*d,y+21+19*sinf(a)*d,
                    .09f+.46f*z,j%3?LH_WHITE:LH_GOLD);
        }
        lh_glow(x+2,y+22,width*.6f,10,0x9dffffcf);
        lh_orbit(x,y+20,width,21,0,.7f,0xfff9ccce);
        lh_orbit(x,y+20,width+1.9f,22.5f,.13f*sinf(t),.35f,0x63eeffbf);
        lh_orbit(x,y,width+4,2,0,.55f,LH_GOLD);
        lh_orbit(x,y,width,1.3f,0,.4f,LH_WHITE);
        for(int i=0;i<24;++i) {
            float a=i*.26179939f+t;
            float r=i%3?.45f:1.8f;
            lh_star(x+(width+.7f)*cosf(a),y+20+21*sinf(a),r,i%3?LH_MINT:LH_WHITE);
        }
        for(int i=0;i<12;++i) {
            float u=((int)gate.angle+i*23)%90/90.f;
            lh_disc(x+width*.68f*sinf(t+i*7+u*3),y+38*u,(1-u)*.77f,i%2?LH_MINT:LH_GOLD);
        }
    } else {
        lh_box(gate.x-8,gate.y,16,1.5f,0,LH_RED);
        lh_orbit(gate.x,gate.y,11,2,0,.43f,LH_RED);
        lh_glow(gate.x,gate.y+9,11,11,0xeb29457a);
        lh_box(gate.x-5,gate.y+5,1.6f,9,9,LH_RED);
        lh_box(gate.x+4,gate.y+5,1.6f,9,-9,LH_RED);
    }

    HSD_StateInvalidate(-1);
}

/* Solid shapes sample the white patch in the type atlas. The gradients and
 * facets stay at EFB resolution even when the host window changes size. */
static void lh_point(float x,float y,u32 color)
{
    lh_vertex(x,y,color,.5f,.97f);
}

static void lh_fade(float x,float y,float w,float h,float tilt,u32 a,u32 b)
{
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    lh_point(x+tilt,y,a); lh_point(x+tilt+w,y,a);
    lh_point(x+w,y+h,b); lh_point(x,y+h,b);
    GXEnd();
}

static void lh_glow(float x,float y,float w,float h,u32 color)
{
    GXBegin(GX_TRIANGLEFAN,GX_VTXFMT0,34);
    lh_point(x,y,color);
    for(int i=0;i<=32;++i) {
        float t=i*.19634954f;
        lh_point(x+w*cosf(t),y+h*sinf(t),color&0xffffff00u);
    }
    GXEnd();
}

static void lh_orbit(float x,float y,float rx,float ry,float slope,float thickness,u32 color)
{
    GXBegin(GX_TRIANGLESTRIP,GX_VTXFMT0,194);
    for(int i=0;i<=96;++i) {
        float t=i*.065449847f,c=cosf(t),s=sinf(t);
        lh_point(x+rx*c,y+ry*s+rx*c*slope,color);
        lh_point(x+(rx+thickness)*c,y+(ry+thickness)*s+rx*c*slope,color);
    }
    GXEnd();
}

static void lh_star(float x,float y,float r,u32 color)
{
    GXBegin(GX_TRIANGLEFAN,GX_VTXFMT0,10);
    lh_point(x,y,color);
    for(int i=0;i<=8;++i) {
        float d=(i&1)?.22f*r:r;
        lh_point(x+cosf(i*.78539816f)*d,y+sinf(i*.78539816f)*d,color);
    }
    GXEnd();
}

static void lh_heart(float x,float y,float r)
{
    /* The paired facets share their seams. The left crown catches the light. */
    static const signed char points[][2]={
        {0,-48},{26,-74},{64,-74},{92,-52},{100,-16},{86,18},{0,98},
        {0,27},{39,9},{68,-32},{42,-58},{0,-17}
    };
    static const struct { u8 a,b,c; u32 light,dark; } faces[]={
        {0,1,10,0xffedddff,0xff977eff},{1,2,10,0xffbac0ff,0xffe4acff},
        {2,3,9,0xffe4d7ff,0xff8160ff},{2,9,10,0xff869aff,0xff5839ff},
        {3,4,9,0xff5562ff,0xe62240ff},{4,5,9,0xde093bff,0x990536ff},
        {0,10,11,0xff5d79ff,0xff3d3fff},{10,9,11,0xff344dff,0xfc123aff},
        {11,9,8,0xff132fff,0xd50536ff},{9,5,8,0xe1003aff,0xbd0038ff},
        {11,8,7,0xef033aff,0xef033aff},{8,5,6,0xb2023aff,0x770e3aff},
        {7,8,6,0xff3252ff,0xde0b44ff}
    };
    for(int side=-1;side<=1;side+=2) {
        float u=side*r*.01f,v=r*.01f;
        GXBegin(GX_TRIANGLESTRIP,GX_VTXFMT0,14);
        for(int i=0;i<=6;++i) {
            float dx=points[i][0]*u,dy=points[i][1]*v;
            lh_point(x+dx*1.043f,y+dy*1.06f,i<4?0xffdfbcff:0xff5777ff);
            lh_point(x+dx,y+dy,LH_WHITE);
        }
        GXEnd();
        GXBegin(GX_TRIANGLES,GX_VTXFMT0,3*sizeof faces/sizeof faces[0]);
        for(int i=0;i<(int)(sizeof faces/sizeof faces[0]);++i) {
            int ids[]={faces[i].a,faces[i].b,faces[i].c};
            for(int j=0;j<3;++j) {
                int k=ids[j];
                u32 c=side<0?faces[i].light:faces[i].dark;
                if(k==6) c=0xff677aff;
                if(k==10 && side<0) c=0xffe1cfff;
                lh_point(x+u*points[k][0],y+v*points[k][1],c);
            }
        }
        GXEnd();
    }
    if(r>20) lh_star(x-.62f*r,y-.57f*r,.21f*r,LH_WHITE);
}

static void lh_backdrop(int age)
{
    lh_fade(-lh_pad,0,lh_span(),480,0,0x030622ff,0x16265aff);
    lh_glow(455+lh_pad*.6f,200,430+lh_pad,340,0x4a49d8ba);
    lh_glow(590+lh_pad,355,440,195,0x188dffaa);
    lh_glow(70-lh_pad,420,350,295,0x8b236b77);
    for(int i=0;i<6;++i)
        lh_fade(155+56*i,0,i%2?2:32,480,245,0x86ccff00,0x86ccff12);
    GXBegin(GX_QUADS,GX_VTXFMT0,4*124);
    for(int i=0;i<124;++i) {
        float x=((17+i*131+i*i*7)%641)*(lh_span()/640)-lh_pad,y=(i*47+i*i*3)%479;
        float d=i%7?.62f:1.32f;
        u32 c=i%4?0xa5ccff88:0xfdfaffdd;
        lh_point(x-d,y,c); lh_point(x,y-d,c); lh_point(x+d,y,c); lh_point(x,y+d,c);
    }
    GXEnd();
    for(int i=0;i<9;++i)
        lh_star(((33+i*83)%637)*(lh_span()/640)-lh_pad,(93+i*129)%413,2.3f+1.2f*sinf(age*.04f+i),0xb2efffed);
    lh_fade(-lh_pad,320,lh_span(),160,0,0x05091a00,0x020623df);
}

static void lh_title(float x,float y,float size,float width,const char* title)
{
    lh_type(x+2,y+3,size,width,0x050619ff,title,.17f,0);
    lh_type(x,y,size,width,LH_WHITE,title,.17f,0);
}

static void lh_header(const char* group,const char* title,int live)
{
    lh_fade(-lh_pad,0,lh_span(),79,0,0x060922ff,0x101941ff);
    lh_box(-lh_pad,76,lh_span(),1,0,0x77c4ff9a);
    lh_box(26-lh_room()*.75f,75,92,3,3,LH_GOLD);
    lh_box(125-lh_room()*.75f,75,17,3,3,LH_RED);
    /* On live pages the host draws its ping counter at (10, 16). */
    lh_type(33-lh_room()*.75f,live?30:17,12,460,LH_GOLD,group,.14f,0);
    lh_title(31-lh_room()*.75f,live?55:48,live?30:34,485,title);
    lh_orbit(579+lh_room()*.75f,38,34,23,-.34f,1,0x89caff97);
    lh_heart(579+lh_room()*.75f,36,22);
}

/* The input layer writes three spaces between key and action, then four
 * or more before the next hint. Preserve unstructured prompts verbatim. */
static int lh_pad_keys;
static void lh_button(float x,float y,float w,const char* key)
{
    const int pad=lh_pad_keys && key[0] && !key[1];
    if(pad && (key[0]=='A' || key[0]=='B')) {
        float r=key[0]=='A'?12:10;
        lh_disc(x,y+1,r+2,0x050918ff);
        lh_disc(x,y,r+1,0xd7fcfaff);
        lh_disc(x,y,r,key[0]=='A'?0x00ad79ff:0xe72a44ff);
        lh_text(x,y,14,16,LH_WHITE,key);
    } else if(pad && strchr("XYZLR",key[0])) {
        u32 color=key[0]=='Z'?0x886afaff:0xdce5faff;
        lh_disc(x-5,y,9,color); lh_disc(x+5,y,9,color);
        lh_box(x-5,y-9,10,18,0,color);
        lh_text(x,y,14,17,key[0]=='Z'?LH_WHITE:LH_INK,key);
    } else if(lh_pad_keys && !strcmp(key,"Start")) {
        lh_disc(x-w*.5f+6,y,5,0xdce5faff);
        lh_text(x+6,y,13,w-14,LH_WHITE,"START");
    } else {
        lh_box(x-w*.5f,y-9,w,22,3,0x516290ff);
        lh_fade(x-w*.5f,y-11,w,22,3,LH_WHITE,0xaac5edff);
        lh_text(x+1,y,14,w-5,LH_INK,key);
    }
}

static void lh_controls(const char* label)
{
    lh_fade(-lh_pad,430,lh_span(),50,0,0x040820cb,0x02041aff);
    lh_box(-lh_pad,430,lh_span(),1,0,0x88b8ff88);
    char buf[164];
    char* words[12];
    int n=0;
    strcpy(buf,label);
    for(char* p=buf;*p && n<12;) {
        words[n++]=p;
        while(*p && !(p[0]==' ' && p[1]==' ' && p[2]==' ')) ++p;
        if(*p) { *p++=0; while(*p==' ') ++p; }
    }
    if(!n || n%2 || n==12) {
        lh_text(320,454,16,578,LH_GOLD,label);
        return;
    }
    float width[10],total=0;
    for(int i=0;i<n;++i) {
        width[i]=0;
        for(unsigned char* p=(unsigned char*)words[i];*p;++p)
            if(*p>=32 && *p<127) width[i]+=advances[*p-32]*15.f/LH_EM;
        width[i]+=i%2?26:16;
        total+=width[i];
    }
    float limit=600+lh_room()*1.7f;
    float scale=total>limit?limit/total:1;
    float x=320-(total-18)*scale/2;
    for(int i=0;i<n;i+=2) {
        float key=width[i]*scale,action=(width[i+1]-26)*scale;
        lh_button(x+key*.5f,454,key,words[i]);
        x+=key+8*scale;
        lh_text(x+action*.5f,454,15,action,LH_WHITE,words[i+1]);
        x+=action+18*scale;
    }
}

static void lh_rail(float x,float y,float w,float h,int hot)
{
    float tilt=h*.25f;
    lh_box(x-2,y+3,w+4,h,tilt,0x020421aa);
    lh_fade(x-1,y-1,w+2,h+2,tilt,hot?0xfff6beff:0x7898d4ff,hot?0xff522aff:0x283776ff);
    lh_fade(x,y,w,h,tilt,hot?0xffef8aff:0x263f7cff,hot?0xffa417ff:0x0b1537ff);
    lh_fade(x+tilt*.62f,y,w,h*.38f,tilt*.38f,hot?0xffffff77:0xd9eeff22,0xffffff00);
    if(hot) {
        lh_box(x-9,y,6,h,tilt,LH_RED);
        lh_box(x+w-12,y,3,h,tilt,0xfff6b688);
        lh_box(x+w-6,y,2,h,tilt,0xfff6b688);
    }
}

static void lh_logo(float beat,float offset)
{
    float y=145+beat*3;
    lh_glow(464+offset,y,202,177,0xc25effc4);
    lh_orbit(464+offset,y,136,117,-.25f,1,0xa6d9ff69);
    lh_orbit(464+offset,y,132,114,-.25f,.7f,0xe7f7ff5c);
    lh_orbit(464+offset,y,155,42,-.36f,2,0xffce8cbb);
    lh_orbit(464+offset,y,169,39,-.31f,.8f,0xfffcebaa);
    for(int i=0;i<3;++i) {
        float w=91-i*13;
        for(int side=-1;side<=1;side+=2) {
            float x=464+offset+side*(128-i*12);
            GXBegin(GX_TRIANGLES,GX_VTXFMT0,3);
            lh_point(x,y-31+i*24,0xfff4c7ff);
            lh_point(x-side*w,y-9+i*19,0xffb42bff);
            lh_point(x-side*w,y+12+i*19,0xee4922ff);
            GXEnd();
        }
    }
    lh_glow(464+offset,y,111,112,0xff2552cc);
    lh_heart(464+offset,y-10,81+beat*2);
    lh_star(588+offset,y-68,8+beat*5,LH_WHITE);
    lh_star(360+offset,y+56,6,LH_GOLD);
    lh_type(465+offset,245,27,176,LH_INK,"THE LAST",.2f,.5f);
    lh_type(463+offset,242,27,176,LH_WHITE,"THE LAST",.2f,.5f);
    for(int i=4;i>=0;--i)
        lh_type(461+offset+i,282+i,68,244,i>1?0x090723ff:i?0xa13827ff:LH_GOLD,"HEART",.2f,.5f);
    lh_box(365+offset,320,183,2,2,0xffb548ee);
    lh_box(552+offset,320,12,2,2,LH_RED);
}

static void lh_menu(const CampaignPage* p,float pulse)
{
    int rules=p->kind==LH_RULES,home=!rules && p->section==0;
    int pause=!rules && p->section>=30;
    int compact=p->section==11 && p->rows<=3 && (*p->text[12] || *p->text[13]);
    int confirm=pause && p->rows==2;
    float room=lh_room();
    float slide=home?room*.62f:0;
    if(pause) {
        lh_fade(-lh_pad,0,lh_span(),480,0,0x030622bd,0x030522e6);
        lh_fade(-lh_pad,323,lh_span(),107,0,0x03052200,0x030522ff);
    }
    else lh_backdrop(p->age);
    if(home) {
        lh_logo(pulse,.54f*room+32*(1-lh_arrive(p->age,17)));
        lh_type(41-slide,50,17,272,LH_WHITE,p->text[1],.16f,0);
        lh_box(41-slide,66,65,3,3,LH_RED);
        lh_box(110-slide,67,172+room*.54f,1,1,0x8db5ff9a);
    } else {
        if(pause && !p->rows) {
            lh_backdrop(p->age);
            lh_heart(320,178,52+pulse*2);
            lh_type(320,276,29,549,LH_WHITE,p->text[1],.13f,.5f);
            lh_text(320,326,17,540,LH_GOLD,p->text[15]);
            return;
        }
        lh_header(rules || confirm || (pause && p->cursor<0)?p->text[0]:"THE LAST HEART",
                  pause?(confirm?"CONFIRM":p->cursor<0?"RUN REVIEW":p->text[0]):p->text[1],rules);
        if(rules || pause) lh_text(320,99,16,548,LH_MINT,p->text[rules?14:1]);
    }
    if(!rules && p->section==2) {
        /* Show the two ends of the link on the same axis as the up/down choice. */
        lh_orbit(179,224,123,61,-.46f,1,0x7dceffaa);
        lh_glow(170,215,164,147,0x376fffaa);
        for(int i=0;i<2;++i) {
            int hot=p->cursor==i;
            float y=150+91*i;
            float x=hot?266:255;
            lh_rail(x,y,292,69,hot);
            lh_type(x+151,y+34,26,239,hot?LH_INK:LH_WHITE,p->text[2+2*i],.12f,.5f);
        }
        lh_heart(126,175,42);
        lh_heart(200,267,42);
        for(int i=0;i<4;++i)
            lh_star(151+i*9,207+i*9,3+pulse*2,LH_GOLD);
    } else if(!rules && (p->section==20 || p->section==22)) {
        int join=p->section==20,cols=join?6:13;
        if(join) for(int i=0;i<4;++i) {
            float x=235+i*46;
            char key[]={p->text[2][i],0};
            lh_box(x,89,34,41,4,0x080d2fef);
            lh_box(x,129,34,3,3,i==p->count?LH_GOLD:LH_MINT);
            lh_text(x+19,109,29,30,i<p->count?LH_WHITE:LH_DIM,key);
        }
        for(int i=0;i<(join?36:65);++i) {
            float w=join?60:40,h=join?36:51;
            float x=320-cols*w*.5f+(i%cols)*w,y=(join?145:105)+(i/cols)*h;
            int hot=p->cursor==i && (!join || p->count<4);
            char key[]={(join?"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789":"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.")[i],0};
            lh_fade(x,y,w-3,h-4,0,hot?0xfff5abff:0x344e90ff,hot?0xffb220ff:0x101840ff);
            if(hot) lh_box(x,y+h-4,w-3,3,0,LH_RED);
            lh_text(x+w*.5f-1,y+h*.5f-2,join?19:23,w-6,hot?LH_INK:LH_WHITE,key);
        }
    } else if(!rules && p->section==21) {
        lh_glow(320,143,260,70,0x499bff96);
        lh_type(320,134,53,490,LH_WHITE,p->text[2],.13f,.5f);
        lh_text(320,189,18,550,LH_WHITE,p->text[3]);
        lh_text(320,215,15,557,LH_MINT,p->text[6]);
        for(int i=0;i<2;++i) {
            float x=183+i*274;
            int ready=p->goal&(1<<i);
            lh_fade(x-134,246,255,100,13,0x21356bff,0x060d27ff);
            lh_fade(x-126,246,255,35,5,i?0x3388eaff:0xf43552ff,i?0x204590ff:0x982247ff);
            lh_text(x+4,263,18,210,LH_WHITE,p->text[4+i]);
            lh_type(x-3,312,27,215,ready?LH_MINT:LH_GOLD,ready?"READY":"WAITING",.14f,.5f);
        }
    } else {
        static float focus[5];
        static int previous=-1;
        float step=pause?49:home?53:rules?58:54;
        float top=home?83:compact?103:rules?126:(pause?120:98)+(5-p->rows)*step*.46f;
        if(confirm) {
            lh_text(320,161,21,550,LH_WHITE,p->text[15]);
            lh_text(320,193,16,550,LH_GOLD,p->text[16]);
            top=236;
        }
        for(int i=0;i<p->rows && i<5;++i) {
            int hot=i==p->cursor;
            if(p->age<2 || previous!=p->section) focus[i]=hot;
            focus[i]+=(hot-focus[i])*.35f;
            float w=home?257+room*.54f:pause && p->rows==5?357:462;
            float enter=lh_arrive(p->age-i,11);
            float x=(home?30-slide:308-w/2)+focus[i]*13-34*(1-enter);
            float y=top+i*step,h=step-8;
            float cy=y+h/2;
            const char *label=p->text[2+i*2],*value=p->text[3+i*2];
            u32 ink=hot?LH_INK:LH_WHITE;
            lh_rail(x,y,w,h,hot);
            if(hot) {
                float gleam=(p->age%135)/36.f;
                if(gleam<1) lh_box(x+8+(w-40)*gleam,y+2,12,h-4,9,0xfffee34a);
            }
            if(home) {
                char number[]={'0',(char)('1'+i),0};
                lh_type(x+25,cy,15,26,hot?0xaa252bff:0x92bbeaff,number,.15f,.5f);
                lh_box(x+40,y+8,1,h-16,6,hot?0xa4413377:0x99beff77);
                lh_type(x+55,cy,23+room*.018f,w-65,ink,label,.12f,0);
            } else if(*value) {
                lh_type(x+26,cy,20,213,ink,label,.06f,0);
                lh_box(x+250,y+7,1,h-14,7,hot?0x75242666:0x7b9bee66);
                if(!strcmp(label,"Volume") && value[0]>='0' && value[0]<='9') {
                    int v=0;
                    for(const char* t=value;*t>='0' && *t<='9';++t) v=v*10+*t-'0';
                    for(int j=0;j<10;++j)
                        lh_box(x+273+j*11,cy-7,8,15,3,j*10<v?(hot?LH_INK:LH_MINT):0x64719d70);
                    lh_text(x+416,cy,19,46,ink,value);
                } else lh_type(x+w-20,cy,20,175,hot?0x441736ff:LH_MINT,value,.08f,1);
            } else {
                lh_type(x+w*.5f+5,cy,22,w-47,ink,label,.13f,.5f);
                if(hot) lh_type(x+w-22,cy,20,16,0xa91c35ff,">",.1f,.5f);
            }
        }
        previous=p->section;
        if(compact) {
            lh_text(320,299,17,542,LH_WHITE,p->text[12]);
            lh_text(320,329,16,542,LH_MINT,p->text[13]);
        }
    }
    if(!confirm) {
        int two=*p->text[16]!=0;
        lh_fade(-lh_pad,373,lh_span(),57,0,0x070c28aa,0x070a22db);
        lh_text(320,two?389:400,17,578,LH_WHITE,p->text[15]);
        lh_text(320,*p->text[15]?413:400,15,578,LH_MINT,p->text[16]);
    }
    lh_controls(p->text[17]);
}

/* Rows from the local records report use runs of spaces as column stops.
 * Keep names, hints, fractions and multi-word mode names intact. */
static int lh_fields(char* row,char** field,int capacity)
{
    int n=0;
    while(*row && n<capacity) {
        char* start=row;
        while(*row && !(row[0]==' ' && row[1]==' ' && row[2]==' ')) ++row;
        if(*row) { *row++=0; while(*row==' ') ++row; }
        if(strcmp(start,"/")) field[n++]=start;
    }
    return n;
}

static void lh_tab(const char* title)
{
    char label[164],*field[2];
    strcpy(label,title);
    if(lh_fields(label,field,2)==2) lh_header(field[0],field[1],1);
    else lh_header("THE LAST HEART",title,1);
}

static void lh_medal(float x,float y,int earned)
{
    lh_box(x-11,y+3,8,13,5,earned?LH_RED:0x617496ff);
    lh_box(x+3,y+3,8,13,-5,earned?LH_RED:0x617496ff);
    lh_disc(x,y,11,earned?LH_WHITE:0x768cbcff);
    lh_disc(x,y,9,earned?0xda741eff:0x111838ff);
    lh_star(x,y,8,earned?0xffed82ff:0x8597b7ff);
}

/* The nine emblems follow the local medal report's display order.
 * Unclaimed medals retain a readable engraving and a muted ribbon. */
static void lh_badge(float x,float y,int i,int earned)
{
    static const u32 silk[]={0x27d1adff,0xeb355eff,0xff932aff,0xe92d5cff,0x69cdeeff,
        0x9e74f8ff,0x4dc59aff,0xffad52ff,0xeb436aff};
    const u32 c=earned?silk[i]:0x445e99ff;
    const u32 edge=earned?LH_GOLD:0x7d9dcaff;
    const u32 ink=earned?LH_WHITE:0xb6cce5ff;
    lh_box(x-16,y+6,11,18,5,c); lh_box(x+5,y+6,11,18,-5,c);
    lh_disc(x,y,19,0x040929ff); lh_disc(x,y,17,edge);
    lh_disc(x,y,15,earned?0x733f16ff:0x16233fff);
    lh_disc(x,y,13,earned?0x382134ff:0x233963ff);
    if(i==0 || i==5) {
        if(i==0) {
            lh_orbit(x-4,y,6,6,0,2,ink);
            lh_orbit(x+4,y,6,6,0,2,edge);
        } else {
            lh_star(x-5,y+2,7,ink); lh_star(x+5,y-2,7,edge);
        }
    } else if(i==1) {
        lh_box(x-6,y-8,2,17,0,ink);
        lh_box(x-4,y-8,11,8,2,edge);
    } else if(i==2) {
        lh_orbit(x,y,8,8,0,2,ink);
        lh_box(x-10,y-5,7,6,4,edge);
    } else if(i==3) {
        if(earned) lh_heart(x,y,9);
        else {
            lh_disc(x-3.5f,y-3,5,ink);
            lh_disc(x+3.5f,y-3,5,ink);
            GXBegin(GX_TRIANGLES,GX_VTXFMT0,3);
            lh_point(x-8,y-1,ink); lh_point(x+8,y-1,ink); lh_point(x,y+9,ink);
            GXEnd();
        }
    } else if(i==4) {
        lh_star(x-1,y,10,ink); lh_star(x+7,y-6,4,edge);
    } else if(i==6) {
        lh_box(x-8,y-2,5,10,6,ink); lh_box(x+3,y-2,5,10,-6,ink);
        lh_star(x+5,y-6,4,edge);
    } else if(i==7) {
        lh_box(x-9,y,8,8,1,ink); lh_box(x+1,y,8,8,1,edge); lh_box(x-4,y-10,8,8,1,ink);
    } else {
        for(int j=-1;j<2;++j) lh_box(x+6*j-2,y-7,4,11,j*3,ink);
        lh_box(x-8,y+4,16,3,0,edge);
    }
    if(earned) lh_star(x+13,y-12,6,LH_WHITE);
}

static void lh_swatch(float x,float y,int i)
{
    const LHWeather* sky=&lh_skies[i];
    lh_fade(x,y,100,39,0,sky->zenith|255,sky->haze|255);
    if(i==1) for(int j=0;j<35;++j)
        lh_fade(x+j*2.65f,y+9+sinf(j*.24f)*6,3,20,7,0x68ffdcce,0x35b6f900);
    if(i>=2 && i<=4) {
        lh_glow(x+54,y+20,42,20,0xffb432ff);
        lh_disc(x+54,y+20,12,sky->star);
        if(i==3) lh_disc(x+56,y+19,11,0x22123cff);
    }
    for(int j=0;j<9;++j) {
        float u=x+7+(j*41)%86,v=y+4+(j*j*7)%31;
        if(i==5) lh_fade(u-5,v,1,9,6,sky->star,0x4267ff00);
        lh_star(u,v,j%3?1.2f:3,sky->star);
    }
}

/* Long goals and rewards get two balanced lines. Never drop a word or
 * split a number, and keep a one-line caption at its natural baseline. */
static void lh_lines(float x,float y,float size,float limit,u32 color,const char* label,float slant,float align)
{
    int width=0;
    for(const unsigned char* p=(const unsigned char*)label;*p;++p)
        if(*p>=32 && *p<127) width+=advances[*p-32];
    if(width*size>limit*LH_EM*1.09f) {
        int left=0,best=2*width;
        const char* split=NULL;
        const char* second=NULL;
        for(const char* p=label;*p;++p) {
            /* The page formatter puts extra spaces between whole offers,
             * fighters and rewards. Prefer those boundaries to splitting
             * a name or moving a price onto the next line by itself. */
            if(*p==' ' && p!=label && p[-1]!=' ' && p[-1]!='/' && p-label<164) {
                const char* next=p+1;
                while(*next==' ') ++next;
                if(*next=='/' && next[1]==' ') {
                    ++next;
                    while(*next==' ') ++next;
                }
                int d=width-2*left;
                if(d<0) d=-d;
                if(next==p+1) d+=width;
                if(*next && d<best) { best=d; split=p; second=next; }
            }
            if(*p>=32 && *p<127) left+=advances[*p-32];
        }
        if(split) {
            char line[164];
            int n=(int)(split-label);
            memcpy(line,label,n);
            line[n]=0;
            lh_type(x,y-size*.52f,size,limit,color,line,slant,align);
            lh_type(x,y+size*.52f,size,limit,color,second,slant,align);
            return;
        }
    }
    lh_type(x,y,size,limit,color,label,slant,align);
}

static void lh_caption(float x,float y,float size,float limit,u32 color,const char* label)
{
    lh_lines(x,y,size,limit,color,label,0,.5f);
}

static void lh_ellipse(float x,float y,float rx,float ry,u32 center,u32 edge)
{
    GXBegin(GX_TRIANGLEFAN,GX_VTXFMT0,66);
    lh_point(x,y,center);
    for(int i=0;i<=64;++i) {
        float t=i*.09817477f;
        lh_point(x+rx*cosf(t),y+ry*sinf(t),edge);
    }
    GXEnd();
}

static void lh_turntable(float x,float y,int angle,u32 accent)
{
    lh_glow(x,y+6,165,26,0x76eaff7f);
    lh_ellipse(x,y+6,113,14,0x254588ff,0x0a1334ff);
    lh_orbit(x,y+4,112,14,0,1.2f,0x739adbff);
    lh_ellipse(x,y,112,14,0x78cbfdff,0x18397aff);
    lh_orbit(x,y,112,14,0,1.6f,accent);
    lh_orbit(x,y,94,11,0,.8f,0xeafaffbb);
    for(int i=0;i<24;++i) {
        float t=(15*i-angle)*.017453293f;
        if(sinf(t)<0) continue;
        lh_box(x+107*cosf(t)-2,y+14*sinf(t)+2,4,3,0,i%2?0x667ebdff:accent);
    }
    lh_ellipse(x,y,76,9,0x040819ba,0x06091e00);
}


static void lh_career(const CampaignPage* p)
{
    int tab=p->section;
    for(int i=0;i<4;++i)
        lh_box(436+20*i,60,15,4,2,tab==i?LH_GOLD:0x5767a6ff);
    if(tab==1) {
        float step=202+lh_room()*.56f;
        int unlocked=0;
        for(int i=0;i<9 && *p->text[1+i];++i) {
            int earned=p->goal&(1<<i);
            unlocked+=!!earned;
            char row[164],*f[2];
            strcpy(row,p->text[1+i]);
            if(lh_fields(row,f,2)!=2) continue;
            float x=320+(i%3-1)*step,w=step-10;
            float y=86+i/3*105+9*(1-lh_arrive(p->age-i,14));
            lh_fade(x-w*.5f-2,y,w,98,4,earned?0x71472efa:0x203d72f5,0x070d2bfa);
            lh_box(x-w*.5f-2,y+96,w,2,0,earned?LH_GOLD:0x4d659aff);
            lh_badge(x-w*.5f+32,y+27,i,earned);
            lh_type(x+21,y+29,18,w-64,earned?LH_GOLD:LH_WHITE,f[0],.1f,.5f);
            lh_caption(x,y+70,14,w-16,earned?LH_WHITE:0xc8d9f4ff,f[1]);
        }
        char label[]="0 / 9 earned";
        label[0]+=unlocked;
        lh_text(320,411,15,177,LH_MINT,label);
        return;
    }
    int rows=tab==2?5:tab==3?6:7;
    for(int i=0;i<rows && *p->text[1+i];++i) {
        char row[164],*f[6];
        const char* original=p->text[1+i];
        strcpy(row,original);
        int n=lh_fields(row,f,6);
        if(tab==3 && n==2) {
            float y=111+i*51;
            int active=!strcmp(f[1],"Active");
            lh_fade(33,y-23,570,46,6,active?0x5165b6ff:0x1b3263ef,0x090f2de8);
            lh_swatch(42,y-19,i);
            if(active) lh_box(33,y-23,4,46,6,LH_GOLD);
            lh_type(159,y,17,148,active?LH_GOLD:LH_WHITE,f[0],.08f,0);
            lh_caption(455,y,15,264,active?LH_MINT:LH_WHITE,f[1]);
        } else if(tab==2 && n==5) {
            float y=115+i*60;
            lh_fade(40,y-26,552,54,8,0x243f78ff,0x091131ff);
            lh_box(35,y-26,4,54,8,i?LH_DIM:LH_GOLD);
            lh_type(66,y-10,20,240,LH_WHITE,f[0],.12f,0);
            lh_type(66,y+12,14,222,LH_DIM,f[1],0,0);
            lh_text(324,y,25,92,LH_GOLD,f[2]);
            lh_type(572,y-10,17,185,LH_MINT,f[3],0,1);
            lh_type(572,y+12,13,185,LH_DIM,f[4],0,1);
        } else if(!tab && !i && n==3) {
            const char* metric[]={"RUNS","FIGHTS WON","CLEARS"};
            for(int j=0;j<3;++j) {
                float x=130+190*j;
                lh_rail(x-88,94,163,61,0);
                char* space=strchr(f[j],' ');
                if(space) *space=0;
                lh_type(x,116,26,140,LH_GOLD,f[j],.09f,.5f);
                lh_text(x,142,13,144,LH_WHITE,metric[j]);
                lh_text(260+125*j,178,12,113,LH_DIM,j==1?"WINS":metric[j]);
            }
            lh_type(59,178,12,141,LH_DIM,"CAMPAIGN",.1f,0);
        } else if(!tab && i>=1 && i<=4 && n==4) {
            float y=171+i*37;
            lh_fade(39,y-16,555,33,6,0x1c3264ff,0x0b1535ff);
            lh_type(59,y,17,145,LH_WHITE,f[0],.1f,0);
            for(int j=1;j<=3;++j) {
                char* space=strchr(f[j],' ');
                if(space) *space=0;
                lh_text(135+j*125,y,17,103,j==3?LH_GOLD:LH_WHITE,f[j]);
            }
        } else if(!tab && i>=5) {
            float y=354+(i-5)*42;
            lh_type(60,y,14,104,LH_GOLD,i==5?"FINALES":"SKY",.13f,0);
            lh_type(164,y,16,430,LH_WHITE,i==6 && n==2?f[1]:original,0,0);
        } else {
            if(i==0 && !*p->text[2]) {
                lh_orbit(320,190,73,38,-.26f,1,LH_DIM);
                lh_heart(320,183,46);
                lh_text(320,271,22,540,LH_WHITE,original);
                if(tab==2) lh_text(320,308,16,556,LH_DIM,"Finish a Run to see your team and results here.");
            } else lh_text(320,104+i*35,16,544,LH_WHITE,original);
        }
    }
    lh_text(320,410,15,540,LH_MINT,p->text[16]);
}

static void lh_plinth(float x,float y,float r,u32 accent)
{
    lh_glow(x,y,r*1.6f,22,0x3fa6ffab);
    lh_orbit(x,y+5,r,11,0,3,0x091035ff);
    lh_orbit(x,y,r,11,0,2,accent);
    lh_orbit(x,y,r*.75f,8,0,1,0xd2f8ff99);
}

static void lh_trophy(const CampaignPage* p)
{
    int cleared=p->goal&(1<<p->cursor);
    u32 accent=cleared?LH_GOLD:LH_MINT;
    float floor=p->zoom?335:317;
    /* The pedestal follows the fighter, including free turns in the Run. */
    lh_glow(320,222,222,188,0x57aaffbf);
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    lh_point(266,79,0xb8f8ff33); lh_point(374,79,0xb8f8ff33);
    lh_point(466,floor,0xb8f8ff00); lh_point(174,floor,0xb8f8ff00);
    GXEnd();
    lh_orbit(320,213,146,118,-.15f,1,0x8ef9ff77);
    lh_orbit(320,213,150,124,-.15f,.8f,0x77ccff56);
    lh_turntable(320,floor,p->angle,accent);
    if(p->mesh[0]) lh_model(p->mesh[0],0,320,214,p->zoom?243:206);
    else {
        lh_heart(320,196,26+2*sinf(p->age*.15f));
        lh_text(320,254,14,180,LH_WHITE,"Loading fighter");
    }

    char number[]={'N','o','.',' ',(char)('0'+(p->cursor+1)/10),(char)('0'+(p->cursor+1)%10),0};
    lh_box(28,101,71,20,6,accent);
    lh_type(66,111,15,58,LH_INK,number,.12f,.5f);
    lh_lines(30,156,25,158,LH_WHITE,p->text[1],.12f,0);
    lh_box(30,190,139,1,0,0x88bbef9d);
    lh_type(30,208,14,139,accent,cleared?"CLEARED":"PREVIEW",.08f,0);

    lh_type(605,111,13,142,LH_DIM,"COLLECTION",.1f,1);
    lh_type(605,139,20,148,LH_GOLD,p->text[3],.08f,1);
    lh_box(467,163,138,1,0,0x88bbef9d);
    for(int j=0;j<12;++j) {
        float t=j*.52359878f;
        lh_disc(554+32*sinf(t),211-26*cosf(t),1.5f,0xadd4efff);
    }
    float heading=p->angle*.017453293f;
    lh_disc(554+32*sinf(heading),211-26*cosf(heading),4,accent);
    lh_text(554,211,13,45,LH_WHITE,p->zoom?"ZOOM":"VIEW");
    lh_fade(-lh_pad,342,lh_span(),88,0,0x070f2b81,0x050b20e5);
    lh_text(320,356,15,532,accent,p->text[2]);
    /* Keep all 26 slots visible. Two shelves give every face a full cell
     * even at 4:3. Upload the sheet once before drawing its subrectangles. */
    float step=40+lh_room()*.12f;
    for(int i=0;i<26;++i) {
        float x=320+(i%13-6)*step,y=380+29*(i/13);
        int hot=i==p->cursor,won=p->goal&(1<<i);
        lh_fade(x-step*.5f+1,y-13,step-3,26,2,hot?LH_GOLD:won?0xab6427ff:0x294275ff,
                hot?0xd27628ff:won?0x462838ff:0x0b1635ff);
        if(won || hot) lh_box(x-step*.5f+1,y+12,step-3,2,0,hot?LH_WHITE:LH_GOLD);
        if(!p->art) lh_disc(x,y,4,hot?LH_WHITE:LH_DIM);
    }
    if(p->art) {
        GXTexObj tex;
        memcpy(lh_images,p->art,312*48*4);
        GXInitTexObj(&tex,lh_images,312,48,GX_TF_RGBA8,GX_CLAMP,GX_CLAMP,0);
        GXInitTexObjLOD(&tex,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
        GXLoadTexObj(&tex,GX_TEXMAP0);
        GXBegin(GX_QUADS,GX_VTXFMT0,26*4);
        for(int i=0;i<26;++i) {
            float x=320+(i%13-6)*step,y=380+29*(i/13);
            float r=i==p->cursor?14:11;
            float u=(24*(i%13)+.5f)/312,v=(24*(i/13)+.5f)/48;
            u32 color=i==p->cursor || (p->goal&(1<<i))?0xffffffff:0xcad8f6de;
            lh_vertex(x-r,y-r,color,u,v); lh_vertex(x+r,y-r,color,u+23.f/312,v);
            lh_vertex(x+r,y+r,color,u+23.f/312,v+23.f/48); lh_vertex(x-r,y+r,color,u,v+23.f/48);
        }
        GXEnd();
        lh_begin();
    }
}


static void lh_encounter(const CampaignPage* p)
{
    lh_text(320,98,19,568,LH_GOLD,p->text[1]);
    if(!p->rows) {
        lh_orbit(320,170,76,32,-.2f,1,0x9bbffc87);
        lh_type(320,170,50,100,LH_DIM,"?",.13f,.5f);
        lh_type(320,246,26,550,LH_WHITE,p->text[2],.13f,.5f);
        lh_text(320,288,17,550,LH_DIM,p->text[3]);
    } else if(p->rows==1) {
        /* Keep the models off the copy, even for three opponents. */
        lh_fade(26,119,582,202,6,0x213f7cda,0x070d2eed);
        lh_glow(167,207,146,124,0x5ca6ffe0);
        int n=p->players;
        float step=n==3?84:120;
        float size=n==3?91:n==2?121:156;
        for(int i=0;i<n;++i) {
            float x=167+(i-(n-1)*.5f)*step;
            lh_ellipse(x,213+.5f*size,.47f*size,10,0x03081cdc,0x03081c00);
            lh_model(p->mesh[i],i,x,213,size);
        }
        lh_box(304,131,1,176,5,0x80b7ffc0);
        lh_type(458,142,15,269,LH_GOLD,p->text[2],.09f,.5f);
        lh_caption(458,176,20,267,LH_WHITE,p->text[3]);
        lh_text(458,209,15,270,LH_DIM,p->text[4]);
        lh_box(326,227,260,1,0,0x78afff88);
        if(*p->text[5]) lh_caption(458,251,15,271,LH_MINT,p->text[5]);
        lh_caption(458,*p->text[5]?295:272,16,270,LH_GOLD,p->text[6]);
    } else {
        for(int i=0;i<2;++i) {
            float x=170+i*300;
            int k=2+i*5;
            u32 accent=i?LH_MINT:LH_GOLD;
            lh_fade(x-146,119,286,204,6,0x233d79ee,0x070e2eef);
            lh_box(x-140,119,286,2,0,accent);
            lh_glow(x-88,184,70,68,0x659cffe0);
            lh_model(p->mesh[i],i,x-89,183,90);
            lh_caption(x+46,147,15,166,accent,p->text[k]);
            lh_caption(x+46,181,17,166,LH_WHITE,p->text[k+1]);
            lh_caption(x+46,214,14,166,LH_DIM,p->text[k+2]);
            lh_box(x-130,234,260,1,0,0x82afff88);
            int has_goal=*p->text[k+3]!=0;
            lh_caption(x,255,14,265,LH_MINT,p->text[k+3]);
            lh_caption(x,has_goal?298:276,15,265,LH_GOLD,p->text[k+4]);
        }
    }
}


#include <melee/gm/gmscene.h>
#include <melee/gm/gmvs.h>
#include <melee/gm/types.h>

/* Keep the pointer tip on the fighter even when the two plates fan apart.
 * All coordinates here are in the game's original camera space. */
static void lh_players(int count,int healed)
{
    extern int mu_fighter_screen_position(int,float*,float*);
    float x[2],y[2],plate[2];
    int show[2]={0,0};
    for(int i=0;i<count && i<2;++i) {
        if(!mu_fighter_screen_position(i,&x[i],&y[i])) continue;
        if(!(x[i]>=-lh_pad && x[i]<=640+lh_pad && y[i]>=0 && y[i]<=470)) continue;
        if(y[i]<124) y[i]=124;
        show[i]=1;
        plate[i]=x[i];
    }
    if(show[0] && show[1] && fabsf(x[0]-x[1])<52 && fabsf(y[0]-y[1])<34) {
        float mid=(x[0]+x[1])*.5f;
        if(mid<51-lh_pad) mid=51-lh_pad;
        if(mid>589+lh_pad) mid=589+lh_pad;
        int left=x[1]<x[0];
        plate[left]=mid-26;
        plate[1-left]=mid+26;
    }
    for(int i=0;i<2;++i) if(show[i]) {
        u32 c=i?LH_GOLD:LH_RED;
        float u=plate[i],v=y[i]-11;
        if(u<25-lh_pad) u=25-lh_pad;
        if(u>615+lh_pad) u=615+lh_pad;
        GXBegin(GX_TRIANGLES,GX_VTXFMT0,3);
        lh_point(u-7,v+9,c); lh_point(u+7,v+9,c);
        lh_point(x[i],v+20,c);
        GXEnd();
        if(healed==i+1) {
            lh_box(u-23,v-33,43,20,4,LH_MINT);
            lh_text(u,v-23,13,36,LH_INK,"0%");
        }
        lh_box(u-23,v-12,43,24,4,LH_INK);
        lh_box(u-21,v-10,39,20,4,c);
        lh_type(u,v,15,31,i?LH_INK:LH_WHITE,i?"P2":"P1",.12f,.5f);
    }
}

static void lh_rest(const CampaignPage* p)
{
    /* The host and guest can anchor ping to different horizontal bounds.
     * Leave the first line clear on both, including during the entrance. */
    float inset=p->section?27:0;
    float left=10-lh_pad,right=622+lh_pad;
    float w=right-left;
    float step=lh_arrive(p->age,13);
    float top=inset+5-(p->section?5:48)*(1-step);
    lh_fade(left,top,w,45,7,0x1e397af8,0x040a20ef);
    lh_box(left,top+44,w,2,0,LH_GOLD);
    lh_heart(left+23,top+21,13);
    lh_text(left+48,top+22,20,26,LH_WHITE,p->text[0]);
    lh_type(left+70,top+22,15,w*.24f,p->cursor?LH_GOLD:LH_MINT,p->text[1],.08f,0);
    float div=left+69+w*.25f;
    lh_box(div,top+8,1,29,5,0xaacfef88);
    lh_text(div+54,top+22,14,90,LH_GOLD,p->text[2]);
    float col=div+110,room=right-col-105;
    lh_text(col+room*.5f,top+13,16,room,LH_WHITE,p->text[3]);
    lh_text(col+room*.5f,top+32,13,room,LH_DIM,p->text[4]);
    lh_text(right-47,top+22,14,91,LH_WHITE,p->text[5]);
    int hints=0;
    /* Room objective, next starting damage, win reward, challenge, bonuses. */
    const int lines[]={17,16,18,6,7};
    for(unsigned j=0;j<sizeof(lines)/sizeof(lines[0]);++j) {
        int k=lines[j];
        if(!*p->text[k]) continue;
        float y=inset+54+21*hints++;
        float half=170+lh_room()*.5f;
        u32 ink=k==7 || k==17 ? LH_MINT : LH_GOLD;
        lh_box(320-half,y,2*half,20,5,0x041027ef);
        lh_box(320-half,y,3,20,0,ink);
        lh_text(320,y+10,14,2*half-14,ink,p->text[k]);
    }
    for(int i=0;i<3;++i) {
        float x=lh_x[i],y=lh_y[i];
        if(!p->text[8+i][0] || (i<2 && (x<-lh_pad || x>640+lh_pad))) continue;
        int hot=p->goal&(1<<i),label=8+i;
        float limit=71-lh_pad;
        if(i==2 && (x<limit || x>640-limit)) {
            label=x<limit?15:14;
            y=inset+68;
        }
        if(x<limit) x=limit;
        if(x>640-limit) x=640-limit;
        float floor=inset+110+(hints>2?21*(hints-2):0);
        if(label<14 && y<floor) y=floor;
        if(y>350) y=350;
        if(i==1 && *p->text[8] && fabsf(x-lh_x[0])<130) y+=30;
        u32 color=i==2?(p->cursor?LH_RED:LH_MINT):i?LH_GOLD:LH_RED;
        lh_fade(x-65,y-13,125,26,5,hot?0xfff1acff:0x132957fc,hot?LH_GOLD:0x030820ee);
        lh_box(x-65,y-13,4,26,5,color);
        lh_text(x,y,14,114,hot?LH_INK:i==2?(p->cursor?LH_GOLD:LH_MINT):LH_WHITE,p->text[label]);
    }
    lh_players(p->players,p->count);
    /* The player's vote stays visible alongside the action to undo it. */
    int row=0;
    for(int i=13;i>=11;--i) if(p->text[i][0]) {
        float y=438-27*row++;
        lh_box(right-228,y-12,228,25,5,i==11?LH_RED:0x06102af5);
        lh_text(right-111,y,15,214,i==12?LH_GOLD:LH_WHITE,p->text[i]);
    }
}


/* The game still owns the grid, portraits, hands and coin hit tests.
 * Wider windows have room for a live model beside each end of the grid. */
static void lh_cast(const CampaignPage* p,int i)
{
    int rival=i==1 && p->players==1;
    int selected=p->count&(1<<i);
    float space=lh_room()+21;
    float x=i?618+space*.5f:22-space*.5f;
    float w=space-12;
    u32 tone=rival?LH_MINT:i?LH_GOLD:LH_RED;
    float reveal=lh_arrive(p->age-2*i,15);
    x+=(1-reveal)*(i?35:-35);
    lh_fade(x-w*.5f,76,w,367,0,0x162d5afa,0x04071aff);
    lh_box(x-w*.5f,76,w,3,0,tone);
    float snap=selected?1-lh_arrive(p->stats[i],20):0;
    lh_glow(x,221,w*.67f,147,(tone&0xffffff00)|0x66);
    if(snap>0) {
        lh_orbit(x,222,w*(.46f-.28f*snap),96-54*snap,-.21f,1+snap*3,
                 0xffedaa00|(u32)(230*snap));
        for(int j=0;j<9;++j) {
            float a=.698132f*j;
            lh_star(x+w*(.45f-.24f*snap)*cosf(a),220+(108-46*snap)*sinf(a),snap*6,LH_GOLD);
        }
    }
    lh_type(x,104,17,w-14,tone,rival?"RIVAL":p->players==1?"P1":p->text[3+i*2],.14f,.5f);
    lh_orbit(x,221,w*.41f,84,-.16f,1,0xbdeaff61);
    lh_plinth(x,300,.39f*w,tone);
    if(p->mesh[i]) {
        lh_model(p->mesh[i],i,x,222-7*snap,w*(.94f+.09f*snap));
    } else {
        lh_type(x,221,68,w*.72f,0xaec2f6bb,p->model[i]?"...":"?",.17f,.5f);
    }
    lh_lines(x,351,19,w-12,LH_WHITE,p->model[i]?p->text[11+i]:"Choose fighter",.1f,.5f);
    lh_box(x-w*.43f,391,w*.84f,24,5,selected?tone:0x1a3267ff);
    lh_text(x,403,14,w*.78f,selected && i?LH_INK:LH_WHITE,
            rival?"UP NEXT":selected?(p->cursor?"READY":"PICKED"):p->model[i]?"PREVIEW":"BROWSE");
}

static void lh_select(const CampaignPage* p)
{
    int wide=p->widen>0 && p->widen<.8f;
    int solo=p->players==1, local_rules=*p->text[14]!=0;
    lh_fade(-lh_pad,0,lh_span(),69,0,0x070a25ff,0x203974ff);
    lh_box(-lh_pad,33,lh_span(),1,0,0x7893cfaa);
    lh_type(320,17,20,360,LH_WHITE,"CHOOSE FIGHTERS",.14f,.5f);
    lh_box(-lh_pad,67,lh_span(),2,0,p->goal?LH_GOLD:LH_MINT);
    lh_heart(46,49,12);
    lh_type(105,50,17,85,LH_WHITE,p->players==1?p->text[13]:"TEAM",.15f,.5f);
    lh_box(161,34,101,33,8,p->goal?LH_GOLD:0x080c23cb);
    if(local_rules) {
        lh_type(25,17,14,169,LH_DIM,p->text[17],.09f,0);
        lh_button(183,50,24,p->goal?(p->gamepad?"A":"F"):"Y");
        lh_text(230,50,16,56,p->goal?LH_INK:LH_GOLD,"Rules");
        lh_text(361,50,16,183,LH_WHITE,p->text[14]);
        lh_box(464,41,1,19,0,0x8caded88);
        lh_text(540,50,16,139,LH_MINT,p->text[15]);
    } else {
        lh_text(217,51,15,87,p->goal?LH_INK:LH_GOLD,p->text[0]);
        lh_text(380,51,15,211,LH_WHITE,p->text[1]);
        if(!solo) lh_text(561,51,14,122,LH_MINT,p->text[2]);
    }
    float left=p->players==1?(p->section?178:212):323, w=611-left,mid=left+w/2;
    lh_fade(left,257,640+lh_pad-left,197,0,0x202f63ff,0x060921ff);
    lh_box(-lh_pad,454,lh_span(),26,0,0x060921ff);
    lh_box(left,257,640+lh_pad-left,2,0,LH_DIM);
    lh_box(left,259,2,195,0,0x7990b4aa);
    for(int i=0;i<p->players;++i) {
        float y=262+27*i;
        int picked=p->count&(1<<i);
        lh_fade(left+9,y+2,w*.34f,22,6,i?0xffef94ff:0xff738aff,i?LH_GOLD:LH_RED);
        lh_text(left+w*.20f,y+13,15,w*.31f,LH_INK,solo?(p->model[0]?p->text[11]:"P1"):p->text[3+i*2]);
        lh_text(left+w*.69f,y+13,15,w*.55f,picked?LH_MINT:LH_WHITE,p->text[4+i*2]);
    }
    if(solo) {
        /* Keep both directions next to the palette on the compact roster too. */
        lh_fade(left+10,294,w-18,35,6,0x183d74ff,0x101d43ff);
        lh_box(left+14,294,w-25,1,0,0x698fd4aa);
        if(p->gamepad) lh_text(left+62,311,15,91,LH_MINT,"C-Stick");
        else {
            lh_button(left+40,311,24,"1");
            lh_button(left+w-36,311,24,"2");
        }
        float cx=mid+(p->gamepad?43:2), span=w-(p->gamepad?130:112);
        lh_text(cx-span*.46f,311,18,14,LH_MINT,"<");
        lh_text(cx+span*.46f,311,18,14,LH_MINT,">");
        if(!p->outfit) lh_text(cx,311,16,span-36,LH_WHITE,"Hover to preview colors");
        else if(*p->text[16]) {
            lh_text(cx-span*.14f,311,16,span*.48f,LH_WHITE,p->text[3]);
            lh_text(cx+span*.26f,311,16,span*.28f,LH_GOLD,p->text[16]);
        } else lh_text(cx,311,16,span-36,LH_WHITE,p->text[3]);
    }
    float y=solo?339:323;
    lh_rail(left+12,y,w-20,32,p->cursor);
    lh_type(mid+6,y+16,17,w-38,p->cursor?LH_INK:LH_WHITE,p->text[7],.09f,.5f);
    if(p->cursor) {
        float tx=(p->age%81)/80.f;
        lh_box(left+15+(w-51)*tx,y+1,20,30,6,0xfff4b369);
    }
    if(!solo && local_rules) lh_text(mid,371,15,w-15,LH_MINT,p->text[2]);
    int lowered=solo || local_rules;
    lh_text(mid,lowered?390:375,15,w-15,LH_WHITE,p->text[8]);
    lh_text(mid,lowered?414:401,14,w-15,LH_MINT,p->text[9]);
    lh_text(mid,lowered?438:431,14,w-15,LH_DIM,p->text[10]);
    /* The underlying Teams door says RED even for an individual outfit. */
    if(p->players==1) {
        lh_box(102,259,69,32,0,0x0c1a40ff);
        lh_text(136,275,13,58,LH_MINT,"SOLO");
    }
    /* Preview individual outfits while hovering. Keep the two team doors
     * interactive until a player places a coin. */
    for(int i=0;i<p->players;++i) if(((p->count&(1<<i)) || (p->players==1 && p->model[i])) && p->poses[i]) {
        float x=41+143*i;
        u32 team=p->team[i]==2?0x245bdcff:p->team[i]==3?0x218a63ff:0xbd2444ff;
        if(p->players==1) team=0x22478aff;
        lh_fade(x,292,130,111,0,team,0x070c25ff);
        lh_photo(p->poses[i],i,136,188,x+1,292,128,110,0,0,1,.72f,LH_WHITE);
        lh_box(x,390,130,22,0,0x050c23ff);
        lh_text(x+65,401,15,119,LH_GOLD,p->text[11+i]);
    }
    if(wide) { lh_cast(p,0); lh_cast(p,1); }
}


static void lh_stat(float x,int value,int age,const char* label,const char* exact,u32 color)
{
    int v=(int)(value*lh_arrive(age-6,32)+.5f);
    char digits[12];
    char* p=digits+sizeof digits;
    *--p=0;
    if(exact) *--p='%';
    do { *--p='0'+v%10; v/=10; } while(v && p>digits);
    lh_type(x,297,21,exact?89:52,color,exact && age>=38?exact:p,.09f,1);
    lh_type(x+5,298,13,72,LH_DIM,label,0,0);
}

static void lh_result(const CampaignPage* p)
{
    int win=p->kind==LH_WIN;
    u32 accent=win?LH_GOLD:p->kind==LH_OVER?LH_RED:LH_MINT;
    float enter=lh_arrive(p->age,22);
    float band=lh_room();
    lh_backdrop(p->age);
    lh_fade(-40-lh_pad,88,lh_span()+80,183,32,win?0x433671ff:0x431638ff,0x040b25ee);
    lh_box(-lh_pad,87,lh_span(),2,0,accent);
    lh_text(320,19,14,546,LH_DIM,p->text[0]);
    lh_type(320,55-10*(1-enter),44+5*(1-enter),560,accent,p->text[1],.18f,.5f);
    for(int i=0;i<(win?72:32);++i) {
        float t=(p->age*(1+i%3)+i*53)%178;
        float x=-lh_pad+lh_span()*((i*89)%157)/157.f+6*sinf(i+t*.04f);
        if(win) lh_box(x,90+t,3,5,3*sinf(i+t*.1f),i%3?0xffcf59ae:0x71efe3bb);
        else lh_star(x,267-t,1.1f+(i%4)*.45f,0xff9c8a88);
    }
    for(int i=0;i<p->players;++i) {
        int ready=p->count&(1<<i);
        float side=p->players==1?0:i?1:-1;
        float x=320+side*(144+band*.37f+(1-enter)*65);
        float h=150+10*(1-enter);
        u32 tone=ready?LH_MINT:win?LH_GOLD:LH_RED;
        lh_glow(x,165,162,101,win?0xffbd5099:0xb365e266);
        lh_orbit(x,166,125,62,-.22f,1,win?0xfff4ab7f:0xd283cc88);
        lh_plinth(x,239,99,tone);
        if(p->mesh[i]) lh_model(p->mesh[i],i,x,166,h);
        else if(p->poses[i]) {
            GXTexObj model;
            memcpy(lh_images+i*160*160*4,p->poses[i],160*160*4);
            GXInitTexObj(&model,lh_images+i*160*160*4,160,160,GX_TF_RGBA8,GX_CLAMP,GX_CLAMP,0);
            GXInitTexObjLOD(&model,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
            GXLoadTexObj(&model,GX_TEXMAP0);
            GXBegin(GX_QUADS,GX_VTXFMT0,4);
            lh_vertex(x-76,90,LH_WHITE,0,0); lh_vertex(x+76,90,LH_WHITE,1,0);
            lh_vertex(x+76,242,LH_WHITE,1,1); lh_vertex(x-76,242,LH_WHITE,0,1);
            GXEnd();
            lh_begin();
        } else lh_heart(x,166,24);
        lh_fade(x-119,249,231,27,7,ready?0x296774ff:0x233970ff,0x080e2cff);
        lh_box(x-119,249,4,27,7,tone);
        lh_type(x,262,19,214,ready?LH_MINT:LH_WHITE,p->text[2+i],.12f,.5f);
        if(p->stats[i*2]>=0) {
            lh_stat(x-80,p->stats[i*2],p->age,p->stats[i*2]==1?"KO":"KOs",NULL,tone);
            lh_stat(x+59,p->stats[i*2+1],p->age,"dealt",p->text[4+i],LH_WHITE);
        } else lh_text(x,297,15,245,LH_DIM,p->text[4+i]);
    }
    int note=p->rows?(p->age/150)%p->rows:0;
    if(p->rows) {
        float reveal=lh_arrive(p->age%150,15);
        float reach=270+band*.44f;
        lh_fade(320-reach,315,2*reach,34,6,0x704922f7,0x352239ff);
        if(p->medal && !strncmp(p->text[10+note],"NEW MEDAL",9)) {
            lh_medal(350-reach,325+5*reveal,1);
            lh_star(358-reach,323,9-5*reveal,LH_WHITE);
        } else lh_star(350-reach,331,8,LH_GOLD);
        lh_caption(334,331+3*(1-reveal),15,2*reach-94,LH_GOLD,p->text[10+note]);
        for(int i=0;i<p->rows;++i)
            lh_disc(320+(i-(p->rows-1)*.5f)*10,352,2,i==note?LH_GOLD:LH_BLUE);
    } else lh_caption(320,328,16,560+band,LH_GOLD,p->text[6]);
    lh_text(320,364,15,580+band,LH_WHITE,p->text[7]);
    lh_rail(76,382,480,38,1);
    lh_type(320,401,21,458,LH_INK,p->text[8],.1f,.5f);
    lh_controls(p->text[9]);
}


/* The stage plate and live teams occupy the existing loading interval.
 * The match scene keeps its own camera, countdown and start signal. */
static void lh_versus(const CampaignPage* p)
{
    const int boss=p->goal;
    const u32 enemy=boss?0xff923aff:LH_MINT;
    const float room=lh_room(),span=lh_span();
    float t=p->age*.042f;
    lh_backdrop(p->age);
    lh_fade(-lh_pad,52,span,278,0,0x141038ff,0x050b23ff);
    if(p->art) {
        float w=span+24, h=w*.54f;
        float crop=139/h,pan=.018f*sinf(t*.4f);
        lh_photo(p->art,0,320,160,-lh_pad,52,span,278,.02f+pan,.5f-crop,.98f+pan,.5f+crop,0xb6cce7ff);
    }
    lh_fade(-lh_pad-64,52,span*.5f+32,278,64,0xa10c4099,0x250d36d9);
    lh_fade(288,52,span*.5f+32,278,64,boss?0x961116bd:0x055ca69f,0x081139cf);
    lh_box(287,52,3,278,64,0xffea908d);
    if(boss) for(int j=0;j<28;++j) {
        float u=(p->age+j*23)%77/77.f;
        lh_star(367+(j*83)%260+room*.57f+12*sinf(t+j),314-243*u,3*(1-u)+1,LH_GOLD);
    }
    lh_fade(-lh_pad,0,span,52,0,0x142454ff,0x040921ff);
    lh_box(-lh_pad,50,span,2,0,boss?LH_RED:LH_GOLD);
    lh_type(26-room*.68f,26,16,170,LH_WHITE,p->text[0],.11f,0);
    lh_type(320,26,24,244,boss?LH_GOLD:LH_WHITE,
            *p->text[2]?p->text[2]:p->text[1],.16f,.5f);
    lh_type(613+room*.68f,26,16,170,enemy,*p->text[2]?p->text[1]:"UP NEXT",.11f,1);
    for(int side=0;side<2;++side) {
        int count=side?p->total:p->players;
        if(!count) continue;
        float width=(249+room*.91f)/count;
        for(int j=0;j<count;++j) {
            int i=(side?p->players:0)+j;
            float rise=1-lh_arrive(p->age-2*j,17);
            float x=320+(side?1:-1)*(53+width*count*.5f+rise*82)+(j-(count-1)*.5f)*width;
            float size=width*1.16f,limit=count==1?205:183;
            if(size>limit) size=limit;
            u32 tone=side?enemy:0xff7896ff;
            lh_glow(x,180,width*.63f,121,side?0x639dff7a:0xff538a75);
            lh_plinth(x,271,width*.39f,tone);
            if(p->mesh[i]) lh_model(p->mesh[i],i,x,269-size*.5f+rise*18,size);
            else lh_heart(x,181,19+2*sinf(t));
            lh_fade(x-width*.49f,282,width*.93f,38,6,0x172753fd,0x05091aff);
            lh_box(x-width*.49f,319,width*.93f,2,0,tone);
            lh_lines(x,300,18,width*.88f,LH_WHITE,p->text[10+i],.11f,.5f);
        }
    }
    float pop=1-lh_arrive(p->age-5,16);
    lh_glow(320,181,83,97,boss?0xff451fd2:0xffc126a9);
    lh_orbit(320,181,52,53,-.36f,2,0xffecada6);
    lh_type(322,185,53+pop*24,104,LH_INK,"VS",.2f,.5f);
    lh_type(320,181,53+pop*24,104,LH_GOLD,"VS",.2f,.5f);
    lh_star(361,159,5+2*sinf(2*t),LH_WHITE);
    lh_box(-lh_pad,330,span,2,0,LH_GOLD);
    lh_type(320,359,28,576,LH_WHITE,p->text[3],.12f,.5f);
    lh_caption(320,398,16,580+room,LH_GOLD,p->text[4]);
    lh_fade(-lh_pad,429,span,51,0,0x08122eff,0x03061bff);
    lh_text(320,453,16,570,LH_WHITE,p->text[5]);
}

void last_heart_frame(void)
{
    if (!rest_hooks.page) return;
    CampaignPage p={0};
    if (gm_GetDbPauseFlag(1)) p.paused=gmVs_GetSceneState()->pauser+1;
    p.no_contest=gmVs_GetSceneState()->match_result==OUTCOME_NO_CONTEST;
    extern int last_heart_hover(int seat);
    p.hover[0]=last_heart_hover(0);
    p.hover[1]=last_heart_hover(1);
    p.team_costume=mu_slippi_team_costume;
    p.costume_count=gm_GetNumCostumesForCKind;
    rest_hooks.page(&p);
    lh_pad_keys=p.gamepad;
    if (p.reset_roster) {
        extern void last_heart_clear_pick(void);
        last_heart_clear_pick();
    }
    p.kind=lh_scene_page(p.kind,gm_GetCurrentGameMode(),gm_GetCurrentSceneIndex());
    if (!p.kind) return;
    Mtx44 proj;
    Mtx matrix;
    lh_pad=p.widen>0 && p.widen<1 ? 320*(1/p.widen-1) : 0;
    MTXOrtho(proj,0,480,-lh_pad,640+lh_pad,0,100);
    MTXIdentity(matrix);
    GXSetViewport(0,0,640,480,0,1);
    GXSetScissor(0,0,640,480);
    GXSetProjection(proj,GX_ORTHOGRAPHIC);
    GXLoadPosMtxImm(matrix,0);
    lh_begin();
    if (p.kind==LH_HANDOFF) {
        lh_box(-lh_pad,0,lh_span(),480,0,LH_INK);
        HSD_StateInvalidate(-1);
        return;
    }
    if (p.cue>=1 && p.cue<=3) {
        static const int sounds[]={0,2,1,0};
        lbAudioAx_80024030(sounds[p.cue]);
    }
    int phase=p.age%60;
    float pulse=(phase<30?phase:60-phase)/30.f;
    if(p.kind==LH_TROPHY || p.kind==LH_CAREER || p.kind==LH_MAP) {
        lh_backdrop(p.age);
        lh_tab(p.text[0]);
        if(p.kind==LH_TROPHY) lh_trophy(&p);
        else if(p.kind==LH_CAREER) lh_career(&p);
        else {
            lh_encounter(&p);
            float step=p.total>1?548.f/(p.total-1):0;
            for(int i=0;i<p.total;++i) {
                float x=p.total>1?46+step*i:320;
                unsigned bit=1u<<i;
                int hot=i+1==p.cursor;
                u32 color=i+1<p.count?LH_MINT:i+1==p.count?LH_GOLD:p.revealed&bit?LH_DIM:0x365078ff;
                if(i+1<p.total) lh_box(x,349,step,3,0,i+1<p.count?LH_MINT:0x5776aaff);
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
                if(hot) {
                    lh_disc(x,350,13,LH_WHITE);
                    lh_disc(x,350,12,LH_RED);
                }
                lh_disc(x,350,9,color);
                lh_text(x,350,12,16,known && (p.revealed&bit)?LH_INK:LH_WHITE,
                        known?number+(i<9):"?");
            }
            lh_text(320,404,16,543,LH_DIM,p.text[16]);
        }
        lh_controls(p.text[17]);
    } else if(p.kind==LH_LOAD && p.players) {
        lh_versus(&p);
    } else if(p.kind==LH_LOAD) {
        lh_backdrop(p.age);
        lh_orbit(320,164,302,79,-.16f,1,0x9cbfff88);
        lh_text(320,69,20,548,LH_DIM,p.text[0]);
        lh_fade(-40-lh_pad,115,lh_span()+80,95,35,0x314898ff,0x0a0e32ff);
        lh_box(-lh_pad,207,lh_span(),3,0,LH_GOLD);
        float rise=1-lh_arrive(p.age,18);
        lh_heart(86-lh_room()*.54f-50*rise,156,34+2*pulse);
        lh_type(359+70*rise,163,44,450+lh_room(),LH_GOLD,p.text[1],.17f,.5f);
        lh_text(320,252,26,566,LH_WHITE,p.text[2]);
        lh_text(320,297,19,552,LH_MINT,p.text[3]);
        lh_caption(320,340,17,572,LH_DIM,p.text[4]);
        lh_text(320,396,18,566,LH_WHITE,p.text[5]);
        lh_box(190,439,260,4,4,LH_BLUE);
        lh_box(190+210*pulse,439,50,4,4,LH_GOLD);
    } else if(p.kind==LH_REST) {
        lh_rest(&p);
    } else if(p.kind==LH_GUIDE) {
        lh_backdrop(p.age);
        if(p.section==2) lh_header("SANCTUARY",p.text[0],1);
        else lh_tab(p.text[0]);
        if(p.section==1) {
            for(int i=0;i<p.players;++i) {
                float x=p.players==1?320:170+i*300;
                int k=1+4*i;
                u32 accent=i?LH_GOLD:LH_MINT;
                lh_fade(x-148,88,284,215,9,0x284579ff,0x070d2cff);
                lh_box(x-148,301,284,2,0,accent);
                lh_text(x,107,23,248,accent,p.text[k]);
                lh_text(x,142,16,248,LH_WHITE,p.text[k+1]);
                lh_text(x,182,13,246,LH_DIM,"LAST FIGHT");
                lh_text(x,209,16,254,LH_WHITE,p.text[k+2]);
                lh_text(x,247,13,246,LH_DIM,"RUN TOTAL");
                lh_text(x,272,16,254,LH_WHITE,p.text[k+3]);
            }
            for(int i=0;i<3;++i) lh_caption(320,325+36*i,15,558,i?LH_MINT:LH_GOLD,p.text[9+i]);
        } else if(p.section==2) {
            lh_glow(151,190,146,128,0x559affdd);
            lh_plinth(151,288,96,LH_GOLD);
            lh_model(p.mesh[0],0,151,190,189);
            lh_text(431,114,26,302,LH_WHITE,p.text[1]);
            lh_text(431,156,16,307,LH_GOLD,p.text[2]);
            lh_caption(433,203,17,316,LH_WHITE,p.text[3]);
            lh_caption(433,252,15,316,LH_MINT,p.text[4]);
            lh_caption(320,317,15,563,LH_WHITE,p.text[5]);
            lh_caption(320,355,15,563,LH_MINT,p.text[6]);
            for(int i=0;i<p.total;++i) {
                float x=p.total>1?56+528.f*i/(p.total-1):320;
                if(i==p.cursor) lh_disc(x,398,11,LH_RED);
                lh_disc(x,398,7,p.goal&(1<<i)?LH_GOLD:i==p.cursor?LH_WHITE:0x687eb4ff);
            }
        } else {
            for(int i=0;i<13;++i) {
                float y=97+i*23;
                char* names[2];
                int n=lh_fields(p.text[i+1],names,2);
                for(int j=0;j<2;++j) {
                    float x=180+280*j;
                    lh_fade(x-131,y-10,256,21,5,j<n?0x294783ff:0x10255399,0x0d153cbb);
                    if(j<n) lh_type(x,y,16,225,LH_WHITE,names[j],.1f,.5f);
                    else lh_box(x-6,y,12,2,0,0x93b8ec55);
                }
            }
            lh_text(320,406,16,552,LH_MINT,p.text[15]);
        }
        lh_controls(p.text[17]);
    } else if(p.kind==LH_CHOICE) {
        lh_backdrop(p.age);
        lh_type(320,35,32,440,LH_WHITE,p.text[0],.16f,.5f);
        lh_text(320,69,16,581,LH_GOLD,p.text[1]);
        int large=p.rows==2;
        float step=large?135:54;
        for(int i=0;i<p.rows;++i) {
            float y=91+i*step+12*(1-lh_arrive(p.age-i,9));
            int hot=p.cursor==i || p.goal==i;
            u32 tone=p.total&(1<<i)?LH_RED:LH_GOLD;
            lh_fade(28,y,568,step-5,9,hot?0x345098ff:0x192c64ff,0x080d2eff);
            if(hot) lh_box(23,y,5,step-5,9,tone);
            int item=i<3 && p.goods[i];
            for(int seat=0;seat<2;++seat) {
                if((seat?p.goal:p.cursor)!=i) continue;
                float cy=y+(large?51:14)+seat*(large?27:21);
                int locked=p.count&(1<<seat);
                lh_box(42,cy-9,54,18,4,seat?LH_GOLD:0xf74466ff);
                lh_text(71,cy,13,49,seat?LH_INK:LH_WHITE,
                        seat?(locked?"P2 OK":"P2"):(locked?"P1 OK":"P1"));
            }
            if(item) lh_model(p.mesh[i],i,143,y+(large?64:24),large?84:44);
            if(large) {
                int extra=*p.text[14+i]!=0;
                float x=item?392:347;
                float width=item?367:451;
                lh_type(x,y+(item?40:extra?22:31),22,width,hot?tone:LH_WHITE,p.text[2+i*2],.12f,.5f);
                lh_caption(x,y+(item?77:extra?48:60),14,width,LH_DIM,p.text[3+i*2]);
                if(!item) {
                    lh_box(106,y+(extra?63:76),465,1,0,0x7ba7f774);
                    lh_caption(x,y+(extra?79:99),15,width,LH_GOLD,p.text[12+i]);
                }
                lh_caption(x,y+110,14,width,LH_MINT,p.text[14+i]);
            } else {
                lh_text(item?385:343,y+11,17,item?380:440,hot?tone:LH_WHITE,p.text[2+i*2]);
                lh_caption(item?385:343,y+34,13,item?396:465,0xd0e2ffff,p.text[3+i*2]);
            }
        }
        lh_text(320,385,16,576,LH_GOLD,p.text[16]);
        lh_text(320,410,14,586,LH_WHITE,p.text[17]);
        lh_controls(p.text[18]);
    } else if(p.kind==LH_SELECT) {
        lh_select(&p);
    } else if(p.kind==LH_RECAP) {
        lh_backdrop(p.age);
        lh_type(320,22,23,550,LH_GOLD,p.text[0],.12f,.5f);
        lh_text(320,46,15,568,LH_WHITE,p.text[1]);
        float spread=lh_room()*.65f;
        float card=280+spread;
        int compact=p.rows>4;
        float h=compact?59:100;
        for(int i=0;i<p.players;++i) {
            float x=p.players==1?320:320+(i?1:-1)*(card*.5f+8),y=65;
            u32 accent=i?LH_GOLD:LH_RED;
            float face=h*.85f,mid=x+face*.5f;
            lh_fade(x-card*.5f-3,y,card,h,6,i?0x664268ff:0x284c98ff,0x09102bff);
            lh_box(x-card*.5f-3,y+h,card,2,0,accent);
            if(p.poses[i]) lh_photo(p.poses[i],i,136,188,x-card*.5f+4,y,face,h,0,0,1,.85f,LH_WHITE);
            lh_type(mid,y+h*.32f,compact?19:24,card-face-18,LH_WHITE,p.text[2+2*i],.1f,.5f);
            lh_text(mid,y+h*.73f,14,card-face-15,LH_MINT,p.text[3+2*i]);
        }
        float bar=83+h;
        float width=552+2*spread;
        if(p.total>0) for(int i=0;i<p.total;++i) {
            float step=width/p.total;
            lh_box(320-width*.5f+i*step,bar-4,step-3,7,2,i<p.count?LH_GOLD:0x526897ff);
        }
        lh_text(320,bar+17,13,588+2*spread,LH_DIM,p.text[15]);
        float top=bar+39;
        lh_text(119-spread*.65f,top,12,160,LH_GOLD,"RIVALS");
        lh_text(234-spread*.25f,top,12,74,LH_GOLD,"RESULT");
        lh_text(400+spread*.27f,top,12,206,LH_GOLD,"GOAL");
        lh_text(566+spread*.78f,top,12,80,LH_GOLD,"HEART");
        int step=compact?26:36;
        for(int i=0;i<p.rows;++i) {
            float y=top+11+step*(i+.5f);
            char* row[6]={p.text[8+i]};
            int n=1;
            for(char* c=row[0];*c && n<6;++c) if(*c=='\t') {
                *c=0;
                row[n++]=c+1;
            }
            lh_fade(20-spread,y-step*.5f,596+2*spread,step-2,4,0x253d73ff,0x0c1338ff);
            if(n==6) {
                int won=!strcmp(row[2],"WON");
                u32 color=won?LH_MINT:0xff8098ff;
                lh_box(20-spread,y-step*.5f,4,step-2,4,color);
                lh_text(42-spread,y,14,23,LH_DIM,row[0]);
                lh_caption(125-spread*.65f,y,14,132+spread*.65f,LH_WHITE,row[1]);
                lh_text(224-spread*.25f,y,14,48,color,row[2]);
                lh_text(265-spread*.22f,y,13,28,LH_DIM,row[3]);
                lh_caption(401+spread*.27f,y,13,222+spread*.9f,LH_WHITE,row[4]);
                lh_text(569+spread*.78f,y,13,80+spread*.3f,LH_GOLD,row[5]);
            } else lh_text(320,y,14,564,LH_WHITE,row[0]);
        }
        lh_caption(320,409,14,564+spread,LH_MINT,p.text[6]);
        lh_controls(p.text[7]);
    } else if (p.kind==LH_FIGHT) {
        int pad=*p.text[8]?21:0;
        lh_fade(9-lh_pad,9+pad,157,40,7,0x233e7afa,0x04091de8);
        lh_box(9-lh_pad,47+pad,157,2,0,LH_GOLD);
        lh_heart(31-lh_pad,26+pad,13);
        lh_text(54-lh_pad,28+pad,19,23,LH_WHITE,p.text[0]);
        lh_text(115-lh_pad,26+pad,14,90,LH_GOLD,p.text[1]);
        for(int i=0;i<p.total;++i)
            lh_box(76-lh_pad+i*81.f/p.total,38+pad,72.f/p.total,3,1,i<p.count?LH_GOLD:LH_BLUE);
        if (*p.text[4]) {
            lh_box(9-lh_pad,49+pad,131,19,4,0x071127d8);
            lh_text(76-lh_pad,58+pad,11,119,LH_WHITE,p.text[4]);
        }
        if (*p.text[2]) {
            lh_box(452+lh_pad,9,171,52,8,0x071127e8);
            lh_text(541+lh_pad,21,14,157,p.goal<0?LH_RED:p.goal?LH_MINT:LH_GOLD,p.text[2]);
            lh_caption(541+lh_pad,43,12,157,LH_WHITE,p.text[3]);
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
            lh_box(12-lh_pad,70+pad,164,22,4,0x071127df);
            lh_text(95-lh_pad,81+pad,12,152,LH_MINT,p.text[7]);
        }
        if(*p.text[8]) {
            char* stats[5];
            u32 color=p.section==2?LH_RED:p.section?LH_GOLD:LH_MINT;
            if(lh_fields(p.text[8],stats,5)==5) {
                int y=*p.text[2]?64:9;
                lh_fade(442+lh_pad,y,184,40,5,0x142950ec,0x03081ce5);
                lh_text(495+lh_pad,y+10,13,87,color,stats[0]);
                lh_text(582+lh_pad,y+10,13,75,LH_WHITE,stats[1]);
                lh_text(483+lh_pad,y+29,11,78,LH_DIM,stats[2]);
                lh_text(549+lh_pad,y+29,11,49,LH_DIM,stats[3]);
                lh_text(601+lh_pad,y+29,11,46,LH_DIM,stats[4]);
            } else {
                lh_box(393+lh_pad,77,232,21,4,0x040921ea);
                lh_text(511+lh_pad,87,13,220,color,p.text[8]);
            }
        }
    } else if (p.kind==LH_RULES || p.kind==LH_MAIN) {
        lh_menu(&p,pulse);
    } else {
        lh_result(&p);
    }
    /* Leave the first playable frame and live stage completely clear. */
    if(p.age<10 && (p.kind==LH_LOAD || (p.kind>=LH_WIN && p.kind<=LH_OVER))) {
        float edge=650+lh_pad-(750+2*lh_pad)*lh_arrive(p.age,10);
        lh_box(edge-800-2*lh_pad,0,800+2*lh_pad,480,65,LH_INK);
        lh_box(edge,0,8,480,65,LH_GOLD);
    }
    HSD_StateInvalidate(-1);
}
