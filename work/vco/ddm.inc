// SPDX-License-Identifier: MPL-2.0
// Korg DDM-110 Super Drums and DDM-220 Super Percussion (1984-85) in one engine (0.6).
// The originals play 8-bit PCM at about 16 kHz with no reconstruction filter worth the name: the grit and the
// images above 8 kHz are part of the sound, so the samples are held, not interpolated. A personal build
// carries Mario's sample sets (tools/ddm_samples.py, never published); the public build synthesizes each voice
// and passes it through the same 8-bit, 16 kHz stage.
#if defined(__has_include)&&!defined(DDM_NO_PRIVATE)
#if __has_include("ddm_samples_private.h")
#include "ddm_samples_private.h"
#endif
#endif
#ifndef DDM_HAVE_SAMPLES
#define DDM_HAVE_SAMPLES 0
#endif
enum { DDM_VOICES=18, DDM_ACCENT=9 };
// 0.7: the voices in the machines' own pad order (after ACCENT, which is a step flag here)
// 110: bass, snare, rim, hi tom, lo tom, closed HH, open HH, cymbal, claps
// 220: hi conga, lo conga, timbale, wood block, cowbell, hi agogo, lo agogo, cabasa, tambourine
const char *const ddm_voice_name[DDM_VOICES+1]={"Bass drum","Snare","Rim shot","High tom","Low tom",
    "Closed hat","Open hat","Cymbal","Hand clap","High conga","Low conga","Timbale","Woodblock","Cowbell",
    "High agogo","Low agogo","Cabasa","Tambourine","Accent"};
// the 0.6 order of each voice, to convert patterns saved by 0.6
static const uint8_t ddm_from06[18]={0,1,4,3,2,8,5,6,7, 9+1,9+0,9+2,9+6,9+5,9+4,9+3,9+7,9+8};
uint16_t ddm_remap06(uint16_t m,int k){
    uint16_t r=m&(1u<<9);
    for(int v=0;v<9;v++)if(m&(1u<<v))r|=(uint16_t)(1u<<(ddm_from06[9*k+v]-9*k));
    return r;
}
DdmBank ddm;
const int ddm_has_samples=DDM_HAVE_SAMPLES;
typedef struct {uint32_t pos;float gain,env,phase,pitch,noise_lp,noise_hp;int on;} DdmPlayer;
static DdmPlayer ddm_play[DDM_VOICES];
static float ddm_hold,ddm_clock;
static unsigned ddm_step[2];
// synthetic voices: base pitch Hz, pitch drop, decay per 16 kHz sample, noise share, noise colour (0 dark..1 bright)
typedef struct {float hz,drop,decay,noise,bright;} DdmSynth;
static const DdmSynth ddm_synth[DDM_VOICES]={
    {58,2.6f,0.99930f,0.04f,0.2f},{185,0.6f,0.99780f,0.70f,0.7f},{1650,0.f,0.9880f,0.30f,0.8f},{150,0.7f,0.99905f,0.05f,0.3f},
    {98,0.7f,0.99920f,0.05f,0.3f},{0,0.f,0.99600f,1.f,1.f},{0,0.f,0.99935f,1.f,1.f},{0,0.f,0.99978f,1.f,0.95f},
    {1100,0.f,0.99800f,0.97f,0.6f},
    {290,0.25f,0.99860f,0.03f,0.4f},{196,0.25f,0.99880f,0.03f,0.4f},{520,0.12f,0.99930f,0.10f,0.6f},{1220,0.f,0.99500f,0.f,0.5f},
    {545,0.f,0.99820f,0.f,0.5f},{990,0.f,0.99930f,0.f,0.5f},{660,0.f,0.99935f,0.f,0.5f},
    {0,0.f,0.99600f,1.f,0.9f},{0,0.f,0.99840f,1.f,0.98f}};
static float ddm_level(int v){
    int toms=v==3||v==4,hats=v==5||v==6,cym=v==7,rim=v==2||v==8;
    float g=v<9?UNIT(DDM,2):UNIT(DDM,6);
    if(toms)g*=UNIT(DDM,8);
    if(hats)g*=UNIT(DDM,9);
    if(cym)g*=UNIT(DDM,10);
    if(rim)g*=UNIT(DDM,11);
    return g;
}
void ddm_hit(int v,float vel){
    if(v<0||v>=DDM_VOICES)return;
    if(v==5)ddm_play[6].on=0;                      // the closed hat chokes the open one
    DdmPlayer *p=&ddm_play[v];
    *p=(DdmPlayer){.pos=0,.gain=vel,.env=1,.pitch=1,.on=1};
}
// one voice at the machine's own 16 kHz
static float ddm_voice16(int v){
    DdmPlayer *p=&ddm_play[v];
#if DDM_HAVE_SAMPLES
    if(VAL(DDM,14)){
        uint32_t i=p->pos++;
        if(i>=ddm_len[v]){p->on=0;return 0;}
        return ddm_pcm[v][i]*(1.f/128.f);
    }
#endif
    const DdmSynth *s=&ddm_synth[v];float out=0;
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    float n=(int32_t)seed*(1.0f/2147483648.0f);
    p->noise_lp+=(0.15f+0.8f*s->bright)*(n-p->noise_lp);
    float nz=s->bright>0.9f?n-p->noise_lp*0.9f:p->noise_lp;
    if(s->hz>0){
        p->phase=wrap(p->phase+s->hz*(1+s->drop*(p->pitch-0.02f))/16000.f);p->pitch*=0.9965f;
        float tone=sinus(p->phase);
        if(v==13||v==14||v==15)tone=(p->phase<0.5f?1:-1)*0.6f+0.5f*sinus(wrap(p->phase*1.48f));  // bells
        if(v==2||v==12)tone=sinus(p->phase)*0.9f;
        out=tone*(1-s->noise);
    }
    out+=nz*s->noise*(v==8?(p->pos<480&&p->pos%160<60?1.f:0.45f):1.f);
    out*=p->env;p->env*=s->decay;p->pos++;
    if(p->env<0.0005f)p->on=0;
    return out;
}
// the mixed kit at 16 kHz, 8-bit, held until the next 16 kHz tick (no smoothing, as the DAC)
static float ddm_audio(void){
    ddm_clock+=16000.f/RATE;
    while(ddm_clock>=1.f){
        ddm_clock-=1.f;
        float sum=0;
        for(int v=0;v<DDM_VOICES;v++)if(ddm_play[v].on)sum+=ddm_voice16(v)*ddm_play[v].gain*ddm_level(v);
        float grit=UNIT(DDM,13);
        float steps=256.f-200.f*grit*grit;                       // 8 bits .. coarser
        sum=fm_clampf(sum,-1,1);
        ddm_hold=(float)(int)(sum*steps*0.5f)/(steps*0.5f);
    }
    return ddm_hold*0.95f;
}
// The 16th-note clock (beat()): each machine plays its chosen pattern up to LAST STEP
static void ddm_beat(void){
    int last=VAL(DDM,12)+1;
    for(int k=0;k<2;k++){
        int run=VAL(DDM,4*k),pat=VAL(DDM,4*k+1);
        unsigned step=ddm_step[k]%last;
        if(run){
            uint16_t mask=ddm.pattern[k][pat][step];
            float vel=(mask&(1u<<DDM_ACCENT))?0.6f+0.4f*UNIT(DDM,4*k+3)+0.35f*UNIT(DDM,4*k+3):0.62f;
            for(int v=0;v<9;v++)if(mask&(1u<<v))ddm_hit(9*k+v,fm_minf(vel,1.f));
        }
        ddm_step[k]=step+1;
    }
}
static void ddm_reset(void){ddm_step[0]=ddm_step[1]=0;}
// Starting patterns (the machines came empty: these are the usual grooves of 1985)
static void ddm_defaults(void){
    static const char *const p110[8][10]={
        {"x...x...x...x...","....x.......x...",0,0,0,0,"x.x.x.x.x.x.x.x.",0,0,"x.......x......."},       // rock
        {"x...x...x...x...","....x.......x...",0,0,0,"............x...","x.x.x.x.x.x.x.x.","..x...x...x...x.",0,"x...x...x...x..."},   // disco
        {"x.....x...x.....","....x.......x..x",0,0,"..........x.....",0,"xxxxxxxxxxxxxxxx",0,0,"x...x...x...x..."},   // funk
        {"x..x..x...x.....","....x.......x...",0,0,0,"....x.......x...","x.x.x.x.x.x.x.x.",0,0,"x...........x..."},   // electro
        {"x.......x.x.....","....x.......x...","..............x.","............x...",0,0,"x.x.x.x.x.x.x.x.",0,"x...............","x..............."},   // new wave
        {"x.....x.x.......","....x.......x...",0,0,"x..x..x...x.x...",0,"x.x.x.x.x.x.x.x.",0,0,"x.......x......."},   // ska / reggae
        {"x...............","........x.......",0,0,0,0,"x...x...x...x...",0,0,"x..............."},   // ballad
        {"x.x.x.x.x.x.x.x.","....x.......x...","xxxx............","....xxxx........",0,"............x...","x.x.x.x.x.x.x.x.",0,"x...............","x...x...x...x..."}};   // fill
    static const char *const p220[8][10]={
        {"x.....x.........","...x......x..x..",0,0,0,"x...x...x...x...",0,"x.x.x.x.x.x.x.x.",0,0},       // bossa
        {"x..x....x..x....","..x...x...x...x.",0,"x.......x.......","...x.......x....",0,0,"xxxxxxxxxxxxxxxx",0,"x..............."},   // samba
        {"x.......x.......","...x..x....x..x.","x.......x.......",0,0,"x...x...x.x.x...",0,"x.x.x.x.x.x.x.x.",0,0},   // cha cha
        {"x..x..x.........","....x..x....x..x",0,0,0,"x..x..x...x.x...","..x.......x.....",0,"x.x.x.x.x.x.x.x.",0},   // salsa
        {"x.....x...x.....","..x.....x.....x.","............x.x.",0,0,0,0,"x.x.x.x.x.x.x.x.",0,0},   // rumba
        {"x...x...x...x...","..x...x...x...x.",0,"x.......x.......","....x.......x...",0,0,0,"x.x.x.x.x.x.x.x.",0},   // afro
        {0,0,0,0,0,"x...x...x...x...",0,"x.x.x.x.x.x.x.x.",0,0},   // cowbell
        {"x.....x.x.......","...x......x..x..","..............xx",0,0,0,"x.......x.......","x.x.x.x.x.x.x.x.","x...x...x...x...",0}};  // fill
    for(int k=0;k<2;k++)for(int p=0;p<32;p++)for(int i=0;i<16;i++){
        uint16_t m=0;
        if(p<8)for(int v=0;v<10;v++){const char *g=k?p220[p][v]:p110[p][v];if(g&&g[i]=='x')m|=1u<<v;}
        ddm.pattern[k][p][i]=ddm_remap06(m,k);   // the grooves were written in the 0.6 order
    }
}
