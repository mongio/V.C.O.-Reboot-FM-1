// SPDX-License-Identifier: MPL-2.0
#include "engine.h"
#include "plat.h"
#include "fastmath.h"
#include "panels.h"

#define RATE 22050
#define MASK 511
#define POLY 8
#define VAL(m,p) (studio.val[m][p])
#define UNIT(m,p) (VAL(m,p)*0.01f)
#define TAU 6.2831853f
#define MAGIC 0x56434f32u
Studio studio;
volatile int vco_governor;
#include "factory.inc"
enum { SPRING_A=733, SPRING_B=907 };   // 33.2 and 41.1 ms: the two springs's transit times
static float sine_table[513], organ_table[2][513], hz[128];
static uint8_t registration[13], table_ready;
static uint32_t seed=25173, tick_id;
static float previous_l, previous_r, master_gain;
static unsigned running, phase_step[2], measure_sr, measure_dr, seq_cursor, arp_cursor, arp_gate, seq_note=48;
static float step_left, gate_left,sh_clock_left;
static int seq_gate;
typedef struct {float value; int stage;} Env;
typedef struct {int note, next, gate, prev_gate, glide_legato; float pitch, osc[2], lfo, random, filter[4], hp[2], env1, delay1, hold2, age; Env env;} Mono;
static Mono mono[3];
typedef struct {uint8_t key[24],n;} Held;
static Held held[3], lower_keys,sh_latched;
typedef struct {int used,note,lower,gate; float p,inc,amp,pluck;} Tone;
static Tone tone[2][POLY];
static uint8_t poly_next[2],maker_pressure[128],channel_pressure;
typedef struct {float amp[6],phase,sn_phase,pitch,metal[4],prev_noise,body,hp; unsigned clap_age;} Drums;
static Drums drums[3];
static float envelope_follow, esp_band, esp_low, esp_prev, esp_pitch, esp_period, esp_age;
static int esp_edge, esp_trigger,esp_synced,esp_locked;
static float cross_offset;
static float acc_phase, acc_gate, acc_inc, chord_gate;

static const int bpm_base=45;
// 0.7 sends: per source, the share through the pedals, into the DOD, into the spring, and the pan (L/R gains)
enum { S_MS, S_SH, S_DR, S_SR, S_ORGAN, S_PARTNER, S_ARP, S_MAKER, S_DDM, S_P800, SOURCES };
typedef struct {float ped,dod,spr,l,r;} SendGain;
static SendGain send_gain[SOURCES];
static float send_env[SOURCES];
// machine and the indices of its PEDALS, DOD, SPRING, PAN controls
static const uint8_t send_map[SOURCES][5]={
    {MS,68,69,70,71},{SH,40,41,42,43},{DR,20,21,22,23},{SR,8,9,10,11},
    {ORGAN,52,53,54,55},{ORGAN,52,56,54,55},{ORGAN,58,57,54,59},
    {MAKER,28,29,30,31},{DDM,16,17,18,19},{P800,48,49,50,51}};
static void sends_update(void){
    for(int s=0;s<SOURCES;s++){
        const uint8_t *k=send_map[s];float pan=UNIT(k[0],k[4]);
        send_gain[s]=(SendGain){UNIT(k[0],k[1]),UNIT(k[0],k[2]),UNIT(k[0],k[3]),fm_minf(1.f,2.f*(1.f-pan)),fm_minf(1.f,2.f*pan)};
    }
}
const float sync_beats[9]={0,0.25f,1/3.f,0.5f,0.75f,2/3.f,1,1.5f,2};
// cycles per second of one division at the master tempo (sync 1..8)
float tempo_hz(int sync){return (float)(bpm_base+VAL(DR,7))/(60.f*sync_beats[sync]);}

#include "arranger.inc"
static float bend[2],wheel[2],sh_sample,sh_slew,pink_a,pink_b;
static int sh_clock_prev;
static float p8_bend;
void vco_bend(int m,int v){if(m==MS||m==SH)bend[m]=fm_clampf((v-8192)/8192.f,-1,1);if(m==P800)p8_bend=fm_clampf((v-8192)/8192.f,-1,1);}
void vco_wheel(int m,int v){if(m==MS||m==SH)wheel[m]=v/127.f;}

static float acc_chord_phase[5];
typedef struct {float phase[2],inc[2],amp,lp,hold;int voices;unsigned idx;} BravLine;
static BravLine brav[4];
static float brav_led[3];
// Controls added after 0.6 (index >= 4 x its 0.6 pages): a 0.6 studio, preset or scene has zeros there, so they
// take their initial values (sends at 100, pans in the middle, sync off ...)
const uint8_t pages06[MACHINES]={17,10,5,2,13,7,4,9,2,1,1,1};
void vco_fill_new(uint8_t (*val)[MAXP]){
    for(int m=0;m<MACHINES;m++)for(int p=4*pages06[m];p<4*pages[m];p++)val[m][p]=panels[m][p/4].knob[p%4].initial;
}
float vco_brav_led(int l){return l>=0&&l<3?brav_led[l]:0;}
// 0.8: a 0.6/0.7 SuperPartner. ADD PERCUSSION used to make the chords percussive (now Chord style "Percussive");
// it now switches the percussion group, which those versions always played: on. START "Key" (1) is now
// "Key + continuous", the same behaviour. BALANCE (bass against chords) is now the percussion's tone.
void vco_organ07(uint8_t *o){if(o[SP_PERC]&&!o[SP_STYLE])o[SP_STYLE]=2;o[SP_PERC]=1;}
void vco_from07(uint8_t (*val)[MAXP]){vco_organ07(val[ORGAN]);}
static int detected_hz;
int vco_frequency(void){return detected_hz;}
int vco_esp_gate(void){return esp_trigger;}
static float vib_phase, ensemble_phase, strings_lp, poly_lp;
static float tank_lp[2], dispersion[2][8];
static float cassette_lp[2],cassette_noise[2],wow_phase,flutter_phase;
static int16_t tape_ring[2][256] PLAT_POOL;
static unsigned tape_write;
// 0.6: Hammond/Accutronics Type 4 long tank, two springs (the one Farfisa fitted and the duo also had outside)
static int16_t spring_a[SPRING_A] PLAT_POOL, spring_b[SPRING_B] PLAT_POOL, chorus[512] PLAT_POOL;
static unsigned spring_ix[2], chorus_write;
static float wrap(float x){return x-(int)x;}
static float sinus(float phase){
    float pos=512*wrap(phase);
    int i=(int)pos;
    return sine_table[i]+(pos-i)*(sine_table[i+1]-sine_table[i]);
}
static float noise(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return (int32_t)seed*(1.0f/2147483648.0f);}
static float sat(float v){v=fm_clampf(v,-1.5f,1.5f);return v*(1.0f-0.14814815f*v*v);}
static int16_t pcm(float v){return (int16_t)(fm_clampf(v,-1,1)*32767);}
static float read_ring(const int16_t *buf,int mask,int ix,float delay){
    int whole=(int)delay; float a=buf[(ix-whole)&mask];
    return (a+(delay-whole)*(buf[(ix-whole-1)&mask]-a))*(1.0f/32768);
}
static float blep(float p,float inc){
    if(p<inc){float t=p/inc;return 2*t-t*t-1;}
    if(p>1-inc){float t=(p-1)/inc;return t*t+2*t+1;}
    return 0;
}
static float osc(float p,float d,int wave,float width){
    if(wave==0)return 1-4*fm_fabsf(p-0.5f);
    if(wave==1)return 2*p-1-blep(p,d);
    float q=p+1-width;q-=q>=1;
    return (p<width?1.0f:-1.0f)+blep(p,d)-blep(q,d);
}
#include "rhythm.inc"
#include "ddm.inc"
static float soft(float x);
#include "poly800.inc"
#include "strings.inc"
#include "pedals.inc"
static void push_key(Held *h,int note){
    unsigned i=0;
    while(i<h->n && h->key[i]!=note)i++;
    if(i==24)i=0;
    if(i<h->n){for(;i+1<h->n;i++)h->key[i]=h->key[i+1];h->n--;}
    h->key[h->n++]=(uint8_t)note;
}
static void pop_key(Held *h,int note){
    for(unsigned i=0;i<h->n;i++)if(h->key[i]==note){
        for(;i+1<h->n;i++)h->key[i]=h->key[i+1];
        h->n--;return;
    }
}
static void key_target(int m){
    Held *h=&held[m]; Mono *v=&mono[m];
    v->gate=h->n!=0;
    if(h->n)v->next=h->key[h->n-1];
}
static void registration_update(void){
    const int pos[]={0,1,2,3,4,5,6,7,8,12,13,14,15};
    const int ratio[]={1,3,2,4,6,8,10,12,16,2,4,6,8};
    int change=!table_ready;
    for(int i=0;i<13;i++)if(registration[i]!=VAL(ORGAN,pos[i])){registration[i]=VAL(ORGAN,pos[i]);change=1;}
    if(!change)return;
    table_ready=1;
    for(int p=0;p<=512;p++){
        float upper=0,lower=0;
        for(int j=0;j<13;j++){
            float a=registration[j]*(1.0f/8);
            float harmonic=sine_table[(p*ratio[j])&MASK]*a*a;
            if(j<9)upper+=harmonic;else lower+=harmonic;
        }
        organ_table[0][p]=upper*0.28f;organ_table[1][p]=lower*0.38f;
    }
}
void vco_defaults(void){
    studio=(Studio){.magic=MAGIC,.machine=ORGAN};
    ar_defaults();
    for(int m=0;m<MACHINES;m++)for(int p=0;p<4*pages[m];p++)studio.val[m][p]=panels[m][p/4].knob[p%4].initial;
    ddm_defaults();
    for(int i=0;i<16;i++){
        studio.dr_length[i]=16;
        studio.kit[0][0][i]=(i%8==0?1:0)|(i%8==4?2:0)|(i%2==0?4:0)|(i%8==0?64:0);
        studio.kit[1][0][i]=(i%8==0?1:0)|(i%8==4?2:0)|(i%4==2?4:0);
    }
}
int vco_valid(void){
    if(!ar_valid()||studio.magic!=MAGIC||studio.count>STEPS||studio.machine>=MACHINES||studio.octave< -3||studio.octave>3)return 0;
    for(int m=0;m<MACHINES;m++)for(int p=0;p<4*pages[m];p++)if(VAL(m,p)>panels[m][p/4].knob[p%4].max)return 0;
    for(int j=0;j<2;j++){if(studio.song_count[j]>128)return 0;for(int i=0;i<studio.song_count[j];i++)if(studio.song[j][i]>15)return 0;}
    for(int j=0;j<16;j++)if(studio.dr_length[j]<1||studio.dr_length[j]>16)return 0;
    for(int i=0;i<studio.count;i++)if(studio.melody[i]>129)return 0;
    return 1;
}
void vco_init(void){
    strings_init();rhythm_init();
    for(int i=0;i<=512;i++)sine_table[i]=fm_sinf(i*(TAU/512));
    for(int i=0;i<128;i++)hz[i]=440*fm_exp2f((i-69)*(1.0f/12));
    registration_update();
}
void vco_hit(int kit,int lane,float strength){
    Drums *d=&drums[kit];
    if(lane<0||lane>=6)return;
    rhythm_hit(kit,lane,strength);
    d->amp[lane]=strength;
    if(lane==0){d->phase=0;d->pitch=1;}
    if(lane==1)d->sn_phase=0;
    if(lane==2&&kit==0)d->amp[3]=0;
    if(lane==5)d->clap_age=0;
}
static void partner_on(void);
void vco_note(int m,int note,int vel,int lower){
    if(note<0||note>127||vel<0||vel>127)return;
    if(!vel){vco_release(m,note,lower);return;}
    if(m==MAKER)strings_key(note,1);
    if(m==DR||m==SR){vco_hit(m-DR,note%(m==DR?6:4),vel/127.0f);return;}
    if(m==DDM){ddm_hit(note%DDM_VOICES,vel/127.0f);return;}
    if(m==P800){p8_note(note,1);return;}
    if(m==MS||m==SH||(m==MAKER&&(!VAL(MAKER,11)||note>=65))){
        int i=m==MAKER?2:m;
        if(i==1&&VAL(SH,35)){if(!held[1].n)sh_latched.n=0;push_key(&sh_latched,note);}
        mono[i].glide_legato=held[i].n!=0;push_key(&held[i],note);key_target(i);
        if(!mono[i].env.stage||(i==1&&VAL(SH,32)==0))mono[i].prev_gate=0;
        if(m!=MAKER)return;
    }
    if(m!=ORGAN&&m!=MAKER)return;
    int k=m==MAKER,lo=m==ORGAN&&(lower==1||(lower==0&&note<VAL(ORGAN,9))),idx=-1;
    if(lo){push_key(&lower_keys,note);partner_on();}
    for(int i=0;i<POLY;i++)if(tone[k][i].used&&tone[k][i].note==note&&tone[k][i].lower==lo){idx=i;break;}
    if(idx<0)for(int i=0;i<POLY;i++)if(!tone[k][i].used||!tone[k][i].gate){idx=i;break;}
    if(idx<0)idx=poly_next[k]++%POLY;
    tone[k][idx]=(Tone){.used=1,.gate=1,.note=note,.lower=lo,.inc=hz[note]/RATE,.pluck=1};
}
void vco_pressure(int note,int amount){
    if(note<0)channel_pressure=amount;
    else if(note<128)maker_pressure[note]=amount;
}
void vco_release(int m,int note,int lower){
    if(m==MAKER)strings_key(note,0);
    if(m==P800){p8_note(note,0);return;}
    if(m==MAKER&&note>=0&&note<128)maker_pressure[note]=0;
    if(m==MS||m==SH||m==MAKER){int i=m==MAKER?2:m;pop_key(&held[i],note);key_target(i);}
    if(m!=ORGAN&&m!=MAKER)return;
    int k=m==MAKER;for(int i=0;i<POLY;i++)if(tone[k][i].note==note&&(m!=ORGAN||lower==0||tone[k][i].lower==(lower==1)))tone[k][i].gate=0;
    if(m==ORGAN&&lower!=2)pop_key(&lower_keys,note);
}
#include "superpartner.inc"
// Return a 1-based beat, zero when stopped or waiting for the keyboard.
int vco_partner_beat(int lane){
    if(!running||partner_waiting||!VAL(ORGAN,20))return 0;
    int st=VAL(ORGAN,lane?SP_RHYTHM2:20);
    if(!st||st>15||(lane&&st==VAL(ORGAN,20)))return 0;
    const PartnerStyle *p=&partner_styles[st];
    return 1+((partner_tick+143)%144/12)%(p->steps/p->subdivisions);
}
void vco_play(int yes){
    partner_reset();
    ar_transport(yes);running=yes;step_left=sh_clock_left=0;tick_id=0;__builtin_memset(brav,0,sizeof brav);phase_step[0]=phase_step[1]=measure_sr=measure_dr=arp_cursor=seq_cursor=0;ddm_reset();
    seq_gate=arp_gate=0;gate_left=0;acc_gate=chord_gate=0;
}
int vco_running(void){return running;}
int vco_position(int k){return phase_step[k];}
void vco_silence(void){
    vco_play(0);for(int i=0;i<3;i++){mono[i]=(Mono){0};held[i].n=0;drums[i]=(Drums){.clap_age=0};}
    accent_env=metal_attack=metal_body=clap_burst=clap_room=sn_shell=0;
    sr_body=sr_tick=sr_tail=sr_sn_tick=0;
    for(int i=0;i<DDM_VOICES;i++)ddm_play[i].on=0;
    for(int i=0;i<P8_VOICES;i++){p8[i]=(P8Voice){0};}
    p8_fenv=0;p8_fstage=0;p8_keys_down=0;
    contact_count=0;lower_keys.n=sh_latched.n=0;__builtin_memset(&pkit,0,sizeof pkit);for(int k=0;k<2;k++)for(int i=0;i<POLY;i++)tone[k][i].used=0;
}
static void clock_sh(float interval){
    Held *h=VAL(SH,35)&&sh_latched.n?&sh_latched:&held[1];int mode=VAL(SH,22);
    if(mode&&h->n){
        uint8_t ordered[24];
        for(int i=0;i<h->n;i++){int j=i;while(j&&ordered[j-1]>h->key[i]){ordered[j]=ordered[j-1];j--;}ordered[j]=h->key[i];}
        int n=h->n, j=arp_cursor%n;
        if(mode==2)j=n-1-j;
        if(mode==3&&n>1){j=arp_cursor%(2*n-2);if(j>=n)j=2*n-2-j;}
        seq_note=ordered[j];arp_cursor++;seq_gate=1;arp_gate=1;mono[1].prev_gate=0;
    }else if(VAL(SH,24)&&studio.count){
        int v=studio.melody[seq_cursor%studio.count];seq_cursor=(seq_cursor+1)%studio.count;
        if(v<128){seq_note=clamp(v+VAL(SH,27)-24,0,127);seq_gate=1;mono[1].prev_gate=0;}
        if(v==128)seq_gate=0;
        if(studio.melody[seq_cursor]==129)interval*=2.1f;
    }else{arp_gate=0;seq_gate=0;return;}
    gate_left=interval*(0.08f+0.91f*UNIT(SH,26));
    if(VAL(SH,24)&&studio.count&&studio.melody[seq_cursor]==129)gate_left=interval+2;
}
// 0.8 Bravissimo, after Farfisa's patent US 3,832,479 (L. Aliprandi, 1972) and the Professional 110 owner's manual.
// Three note pickers on the chord: f1 the lowest key, f2 the second from the left, f3 the highest; the three ON
// tabs (columns I, II, III) let f1, f2, f3 through. At each step of the rhythm the programmer picks WHICH note and
// in WHICH octave (as played, or one, two, three octaves down: four octaves; "Arp octaves" 5 adds one more).
// The 15 designs go up, down or up and down, with rhythmic pauses, and change with the rhythm. A note whose ON is
// up leaves a rest, so two ONs give an arpeggio of two notes. LOW: one more divider, an octave down (per column).
// DUET (with its ON): that note leaves the arpeggio and bounces instead - the lowest and the highest of the DUET
// notes alternate (one DUET note: it bounces between two octaves), on the same eighths whatever the rhythm.
// The voice: divider squares (the patent takes the notes from the top octave and divides them), 8' plus 4'.
typedef struct {uint8_t shape;uint32_t mask;} BravDesign;
enum { B_UP, B_DOWN, B_UPDOWN };
static SP_ROM BravDesign brav_design[16]={{0,0},
    {B_UPDOWN,0xffff},{B_UP,0xffff},{B_DOWN,0x5d5d},{B_UPDOWN,0x5555},{B_UP,0xdbdb},{B_DOWN,0xffff},{B_UP,0xffff},
    {B_UPDOWN,0x6db6db},{B_UP,0x6db6db},{B_UPDOWN,0x5555},{B_UPDOWN,0xffffff},{B_UP,0x5555},{B_DOWN,0x5b5b},
    {B_UPDOWN,0x36db6},{B_UP,0xfff}};
// Proposed contours, not ROM transcriptions. Each digit selects a register.
// In Phrases each enabled column owns a separate divider/envelope. A
// smaller chord repeats its available columns instead of inserting holes.
static const char *const phr[16]={"","01232321","01212323","321021","012321","012312","321210",
    "01230123","01232121","01231232","01232101","01233210","0123","321201","012321","012321"};
#ifdef __wasm__
// Editor working copy. No changes to the firmware image or the scene ABI.
int sp_mask(int style,int lane,int value){
    if(style<1||style>15||lane<0||lane>11)return -1;
    PartnerStyle *p=&partner_styles[style];
    uint32_t *field[]={&p->kick,&p->snare,&p->hat,&p->open_hat,&p->bongo,&p->bell,&p->clave,&p->bass,&p->fifth,&p->chord,&p->extra,&brav_design[style].mask};
    if(value>=0)*field[lane]=(unsigned)value&((1u<<p->steps)-1);
    return (int)*field[lane];
}
int sp_head(int style){
    if(!running||partner_waiting||style<1||style>15)return -1;
    const PartnerStyle *p=&partner_styles[style];
    return ((partner_tick+143)%144)/(12/p->subdivisions)%p->steps;
}
#endif
static void brav_voice(int slot,int col,int note,float step_len){
    BravLine *b=&brav[slot];
    b->voices=1;b->inc[0]=hz[clamp(note,0,124)]/RATE;
    b->amp=1;b->hold=step_len*(0.9f+3.5f*UNIT(ORGAN,27));brav_led[col]=1;
}
static void brav_step(int style,int pos,float step_len){
    if(!pk.n||!style)return;
    int sorted[8],n=pk.n>8?8:pk.n;
    for(int i=0;i<n;i++){int j=i;while(j&&sorted[j-1]>pk.key[i]){sorted[j]=sorted[j-1];j--;}sorted[j]=pk.key[i];}
    int f[3]={sorted[0],sorted[n>1?1:0],sorted[n-1]};
    int on[3],duet[3],low[3];
    for(int c=0;c<3;c++){on[c]=VAL(ORGAN,24+4*c);duet[c]=on[c]&&VAL(ORGAN,25+4*c);low[c]=VAL(ORGAN,26+4*c)?12:0;}
    const PartnerStyle *p=&partner_styles[style];
    const BravDesign *d=&brav_design[style];
    int octs=VAL(ORGAN,38)?5:4,len=3*octs;
    if(d->mask&(1u<<pos)){
        unsigned k;
        if(VAL(ORGAN,39)){
            int cols[3],count=0;
            for(int j=0;j<3;j++)if(on[j]&&!duet[j])cols[count++]=j;
            if(count){
                const char *seq=phr[style];
                unsigned length=0;while(seq[length])length++;
                unsigned group=(brav_idx/count)%length;
                int reg=seq[group]-'0';
                if(octs==5){
                    // Insert an additional register above the original summit.
                    unsigned peak=0;while(peak<length && seq[peak]!='3')peak++;
                    group=(brav_idx/count)%(length+1);
                    if(group==peak+1){reg=4;group=peak;}
                    else {if(group>peak+1)group--;reg=seq[group]-'0';}
                }
                int desc=seq[(group+1)%length]<seq[group];
                int lane=brav_idx%count;
                int col=cols[desc?count-1-lane:lane];
                brav_voice(col,col,f[col]+24-12*(octs-1-reg)-low[col],step_len);
                brav_idx++;
            }
        }else{
        if(d->shape==B_UPDOWN){unsigned per=2*len-2;k=brav_idx%per;if(k>=(unsigned)len)k=per-k;}
        else k=brav_idx%len;
        if(d->shape==B_DOWN)k=len-1-k;
        brav_idx++;
        int col=k%3,oct=octs-1-k/3;
        if(on[col]&&!duet[col])brav_voice(brav_slot++&1,col,f[col]+24-12*oct-low[col],step_len);
        }
    }
    int every=p->subdivisions/2;
    if(pos%every==0&&(duet[0]||duet[1]||duet[2])){
        int a=-1,z=-1;for(int c=0;c<3;c++)if(duet[c]){if(a<0)a=c;z=c;}
        int up=brav_duet++&1,col=up?z:a,note=f[col]+12-low[col];
        if(a==z&&up)note+=12;
        brav_voice(VAL(ORGAN,39)?3:2,col,note,step_len*every);
    }
}
static float brav_square(float p,float inc){return (p<0.5f?1.f:-1.f)+blep(p,inc)-blep(wrap(p+0.5f),inc);}
static float bravissimo_audio(void){
    float sample=0;
    int live=running&&pk.n&&VAL(ORGAN,20);
    // DECAY 0: plucked (about 60 ms); 100: held at full until the line moves on
    float u=UNIT(ORGAN,27),held=1.f-1.f/(RATE*(0.06f+6.f*u*u*u)),released=0.9985f;
    for(int l=0;l<4;l++){
        BravLine *b=&brav[l];
        if(l<3)brav_led[l]*=0.9995f;
        if(b->amp<0.00005f)continue;
        if(!live)b->hold=0;
        b->amp*=b->hold>0?held:released;
        if(b->hold>0)b->hold--;
        float v=0;
        for(int k=0;k<b->voices;k++){
            float p=b->phase[k]=wrap(b->phase[k]+b->inc[k]),p2=wrap(2*p);
            if(b->inc[k]<.48f)v+=brav_square(p,b->inc[k]);
            if(b->inc[k]<.24f)v+=.5f*brav_square(p2,2*b->inc[k]);   // 8' + 4'
        }
        b->lp+=0.42f*(v-b->lp);        // the divider's square, softened (about 3 kHz)
        sample+=b->lp*b->amp;
    }
    return sample*0.16f*UNIT(ORGAN,31);
}
static void beat(void){
    ar_beat();
    int j=phase_step[1]%(VAL(SR,1)>=6?12:16);
    int dpat=VAL(DR,1)*8+VAL(DR,2),var=VAL(SR,2);
    int song=VAL(DR,9);
    if(VAL(DR,8)&&studio.song_count[song])dpat=studio.song[song][measure_dr%studio.song_count[song]];
    int dlen=studio.dr_length[dpat],i=phase_step[0]%dlen;
    int b=var==1||(var==2&&(measure_sr&1))||(var>=3&&(measure_sr%((unsigned)4<<(var-3)))==((unsigned)4<<(var-3))-1);
    int spat=VAL(SR,1)*2+b;
    int mask=studio.kit[0][dpat][i], sr=studio.kit[1][spat][j];
    float interval=(RATE*15.0f)/(bpm_base+VAL(DR,7));
    if(VAL(DR,0)&&(mask&64))accent_env=UNIT(DR,4);
    if(VAL(DR,0))for(int l=0;l<6;l++)if(mask&(1<<l))vco_hit(0,l,0.85f);
    if(VAL(SR,0))for(int l=0;l<4;l++)if(sr&(1<<l))vco_hit(1,l,0.9f);
    if(!VAL(SH,25)||(VAL(SH,25)==1&&VAL(DR,0)&&(mask&64)))clock_sh(interval);
    ddm_beat();
    phase_step[0]=(i+1)%dlen;if(!phase_step[0])measure_dr++;phase_step[1]=(j+1)%(VAL(SR,1)>=6?12:16);
    if(!phase_step[1])measure_sr++;
    tick_id++;step_left+=interval;
}
static float drums_out(int k,float n){
    Drums *d=&drums[k];float sum=0;
    if(d->amp[0]>0.0001f){
        d->pitch*=k==1?0.996f:0.994f;d->phase=wrap(d->phase+((k==0?55:k==1?69:85)+(k==1?125:210)*d->pitch)/RATE);
        sum+=sinus(d->phase)*d->amp[0]*(k==0?1.5f-UNIT(DR,5):1);d->amp[0]*=k==1?0.9987f:0.9992f;
    }
    float high=n-d->prev_noise;d->prev_noise=n;
    if(d->amp[1]>0.0001f){
        d->sn_phase=wrap(d->sn_phase+(k==1?202.0f:177.0f)/RATE);
        sum+=(0.5f*sinus(d->sn_phase)+0.57f*high)*d->amp[1]*(k==0?1.5f-UNIT(DR,5):1);d->amp[1]*=k==1?0.9974f:0.9986f;
    }
    if(d->amp[2]+d->amp[3]+d->amp[4]>0.00015f){
        static const float freq[]={354,431,537,817};float metal=0;
        for(int j=0;j<4;j++){d->metal[j]=wrap(d->metal[j]+freq[j]/RATE);metal+=d->metal[j]<0.5f?0.25f:-0.25f;}
        d->body+=0.35f*(metal-d->body);float h=k==0?(metal-d->body+0.22f*high):0.48f*high;
        sum+=h*(k==0?0.5f+UNIT(DR,5):1)*(d->amp[2]*0.57f+d->amp[3]*0.8f+d->amp[4]);
        d->amp[2]*=k==1?0.994f:0.9967f;d->amp[3]*=k==1?0.9996f:0.99935f;d->amp[4]*=0.99976f;
    }
    if(d->amp[5]>0.0001f){
        unsigned age=d->clap_age++;float burst=(age<470&&age%145<53)?1.0f:0.28f;
        d->hp+=0.22f*(n-d->hp);sum+=(n-d->hp)*burst*d->amp[5]*1.4f;d->amp[5]*=0.99935f;
    }
    return sum;
}
typedef struct {float d1,d2,pw,g,h,res,rhp,level,vib,mod,cut,sub,noise;int wave1,wave2,submode,gate;
    // 0.6: what the audio rate needs (MS-20 and SH-101): envelope rates, cutoff without and per unit of EG,
    // the level besides the EG, the PWM's share of the EG
    float ea,ed,es,er,lp_base,lp_env,hp_base,hp_env,lvl_add,vol,pw_env,pw_base;int rise,gate_vca;} Control;
static Control ctrl[3];
static float smooth_time(int v,float maximum){
    float x=v*0.01f;
    return fm_minf(1,16.0f/(1+RATE*maximum*x*x*x));
}
static float env_tick(Env *e,int gate,int attack,int decay,float sustain,int release,int retrig){
    if(retrig)e->stage=1;
    if(!gate)e->stage=3;
    if(e->stage==1){
        e->value+=smooth_time(attack,3);
        if(e->value>=1){e->value=1;e->stage=2;}
    }else if(e->stage==2)e->value+=(sustain-e->value)*smooth_time(decay,1.7f);
    else if(e->stage==3){e->value*=1-smooth_time(release,1.4f);if(e->value<0.00004f){e->value=0;e->stage=0;}}
    return e->value;
}
static float coeff(float v){return fm_clampf(1.4f*fm_exp2f(fm_clampf(v,0,1)*8-8),0.004f,0.86f);}
// Late MS-20 OTA board: two buffered first-order sections with positive
// feedback from their difference (coefficients: ota2x_coeff, at twice the rate).
static float ota_pair(float input,float *z,float g,float peak,int highpass){
    float a=1-g;
    float band=a*(g*input+a*z[0]-z[1])/(1-g*peak*a);
    float drive=input+sat(peak*band);
    float first=g*drive+a*z[0],second=g*first+a*z[1];
    z[0]=2*first-z[0];z[1]=2*second-z[1];
    return highpass?drive-first:second;
}
// 0.6: RC envelope helpers. rc_rate: the per-sample coefficient for a time constant t seconds
// (shape: the attack aims past 1, at 1.25, so 1.6 time constants reach the top, as a charging capacitor).
static float rc_rate(float t,float shape){return fm_minf(1.f,1.f/(1.f+RATE*t/shape));}
static float rc_env(Env *e,Control *c){
    if(c->rise){c->rise=0;e->stage=1;}
    if(!c->gate&&e->stage&&e->stage<3)e->stage=3;
    if(c->gate&&!e->stage)e->stage=1;
    switch(e->stage){
    case 1:e->value+=(1.25f-e->value)*c->ea;if(e->value>=1){e->value=1;e->stage=2;}break;
    case 2:e->value+=(c->es-e->value)*c->ed;break;
    case 3:e->value-=e->value*c->er;if(e->value<0.00003f){e->value=0;e->stage=0;}break;
    }
    return e->value;
}
// tanh, close enough for analogue stages (|error| < 0.03), bounded to +-1
static float soft(float x){x=fm_clampf(x,-3,3);return x*(27+x*x)/(27+9*x*x);}
// tan(pi f / 44100) for the MS-20 at twice the rate; f in Hz up to ~15 kHz
static float tan2x(float f){float x=fm_minf(f,15000.f)*(FM_PI/44100.f),x2=x*x;return x*(1+x2*(0.33333f+x2*(0.13333f+x2*0.05397f)));}
static float ota2x_coeff(float cutoff){float t=tan2x(42.0f*fm_exp2f(7.8f*fm_clampf(cutoff,0,1)));return t/(1+t);}
static void control_tick(int k){
    Mono *v=&mono[k];Control *c=&ctrl[k];int m=k==2?MAKER:k;
    int note=v->next,gate=v->gate;
    if(k==1){if(!VAL(SH,35))sh_latched.n=0;else if(!gate&&sh_latched.n){gate=1;note=sh_latched.key[sh_latched.n-1];}}
    if(k==0&&VAL(MS,34))gate=esp_trigger&&(!VAL(MS,35)||esp_locked);
    if(k==0&&VAL(MS,63))gate=1;
    if(k==1&&running&&(VAL(SH,22)||VAL(SH,24))){gate=seq_gate;note=seq_note;}
    int envpos=k==2?16:12, glide=k==0?23:k==1?21:20;
    if(k==0){
        if(gate)v->hold2=RATE*2*UNIT(MS,22)*UNIT(MS,22);
        if(!gate&&v->hold2>0){gate=1;v->hold2-=16;}
    }
    int rise=gate&&!v->prev_gate, preset=k==2?VAL(MAKER,12):12;
    // Preset contours are initial approximations. Free uses the four live envelope controls.
    static const uint8_t attacks[12]={12,10,4,8,9,7,12,9,28,8,1,1};
    if(k==1&&gate&&VAL(SH,32)==2&&v->lfo<0.1f*fm_exp2f(UNIT(SH,16)*8.228819f)*16/RATE)rise=1;
    int attack=preset<12?attacks[preset]:VAL(m,envpos);
    float amp;
    if(k<2){
        // 0.6: the EG runs at every sample (rc_env); here only its rates. Same time scale as 0.5,
        // shorter minimums (attack 1.5 ms, decay and release 2 ms) and RC curves.
        c->ea=rc_rate(0.0015f+3.0f*UNIT(m,envpos)*UNIT(m,envpos)*UNIT(m,envpos),1.6f);
        c->ed=rc_rate(0.002f+1.7f*UNIT(m,envpos+1)*UNIT(m,envpos+1)*UNIT(m,envpos+1),1);
        c->es=UNIT(m,envpos+2);
        c->er=rc_rate(0.002f+1.4f*UNIT(m,envpos+3)*UNIT(m,envpos+3)*UNIT(m,envpos+3),1);
        if(rise)c->rise=1;
        c->gate=gate;amp=v->env.value;
    }else amp=env_tick(&v->env,gate,attack,VAL(m,envpos+1),UNIT(m,envpos+2),VAL(m,envpos+3),rise);
    if(rise)v->age=0;
    v->prev_gate=gate;v->age+=16.0f/RATE;
    if(k==0){
        float target=gate&&v->age>=3*UNIT(MS,24)*UNIT(MS,24)?1:0;
        v->env1+=(target-v->env1)*smooth_time(VAL(MS,target?25:26),2);
    }
    float keypitch=hz[clamp(note,0,127)],pitch=keypitch;
    if(k==0&&VAL(MS,35)&&esp_pitch>0)pitch=esp_pitch*fm_exp2f((UNIT(MS,36)-0.5f)*2);
    if(v->pitch<1)v->pitch=pitch;
    float pressure=k==2?fm_maxf(channel_pressure,maker_pressure[clamp(note,0,127)])*(1.0f/127)*UNIT(MAKER,25):0;
    int glide_value=VAL(m,glide);
    if(k==1&&(VAL(SH,33)==0||(VAL(SH,33)==2&&!v->glide_legato)))glide_value=0;
    if(k==2&&VAL(MAKER,24)==3)glide_value=clamp(glide_value+(int)(pressure*85),0,100);
    if(!glide_value)v->pitch=pitch;else v->pitch+=(pitch-v->pitch)*smooth_time(glide_value,0.65f);
    float rate=k==2?5.2f:k==1?0.1f*fm_exp2f(UNIT(SH,16)*8.228819f):0.08f*fm_exp2f(UNIT(MS,16)*8);
    // 0.7: MG / LFO on the master tempo (one cycle per division)
    if(k==0&&VAL(MS,MS_MGSYNC))rate=tempo_hz(VAL(MS,MS_MGSYNC));
    if(k==1&&VAL(SH,SH_LFOSYNC))rate=tempo_hz(VAL(SH,SH_LFOSYNC));
    v->lfo+=rate*(16.0f/RATE);
    if(v->lfo>=1){v->lfo-=1;v->random=noise();}
    float lfo=1-4*fm_fabsf(v->lfo-0.5f);
    if(k==0){
        float split=0.02f+0.96f*UNIT(MS,17);
        lfo=v->lfo<split?-1+2*v->lfo/split:1-2*(v->lfo-split)/(1-split);
    }else if(k==1){int w=VAL(SH,17);if(w==1)lfo=v->lfo<0.5f?1:-1;if(w==2)lfo=v->random;if(w==3)lfo=noise();}
    float semis=k==0?12*(lfo*UNIT(MS,37)+v->env1*UNIT(MS,27)):k==1?10*lfo*UNIT(SH,18):lfo*(0.38f*UNIT(MAKER,21)+(VAL(MAKER,24)==2?1.3f*pressure:0));
    if(k==0)semis+=2*(UNIT(MS,56)-0.5f)+12*(bend[0]+wheel[0])*UNIT(MS,57);
    if(k==1)semis+=bend[1]*VAL(SH,28)+wheel[1]*lfo*UNIT(SH,30)*12+(UNIT(SH,31)-0.5f)+12*((int)VAL(SH,34)-1);
    float f=v->pitch/RATE*fm_exp2f(semis/12);
    c->gate=gate;
    if(k==0){
        c->d1=(VAL(MS,35)&&VAL(MS,43)?keypitch/RATE:f)*(float)(1<<VAL(MS,1))*0.25f;c->d2=f*(float)(1<<VAL(MS,5))*0.5f*fm_exp2f((UNIT(MS,6)-0.5f)*2.0f);
        c->wave1=VAL(MS,0);c->wave2=VAL(MS,4);c->pw=0.05f+0.90f*UNIT(MS,2);
        float white=noise();
        pink_a+=0.12f*(white-pink_a);pink_b+=0.014f*(white-pink_b);
        float pink=0.16f*white+0.9f*pink_a+1.6f*pink_b;
        int key_trigger=held[0].n!=0||VAL(MS,63),clock=VAL(MS,61)==0?lfo>0:VAL(MS,61)==1?key_trigger:esp_trigger;
        if(clock&&!sh_clock_prev){
            const float signals[]={pink,white,lfo,v->env1,envelope_follow};
            sh_sample=signals[VAL(MS,60)];
        }
        sh_clock_prev=clock;
        if(!VAL(MS,62))sh_slew=sh_sample;else sh_slew+=(sh_sample-sh_slew)*smooth_time(VAL(MS,62),0.65f);
        float in[]={0,lfo,lfo>=0?1:-1,v->env1,amp,envelope_follow,esp_trigger?1:0,sh_slew,
                    white,pink,bend[0]+wheel[0],(v->next-60)/12.f,key_trigger};
        float mod[7]={0};
        for(int cord=0;cord<4;cord++){
            int source=VAL(MS,44+2*cord),dest=VAL(MS,45+2*cord);
            mod[dest]+=in[source]*(UNIT(MS,52+cord)*2-1);
        }
        c->d1*=fm_exp2f(mod[1]);c->d2*=fm_exp2f(mod[2]);
        c->pw=fm_clampf(c->pw+0.45f*mod[3],0.03f,0.97f);
        c->lp_base=UNIT(MS,10)+0.55f*(lfo*UNIT(MS,19)+mod[5])+envelope_follow*UNIT(MS,33)+wheel[0]*UNIT(MS,59);
        c->lp_env=0.55f*UNIT(MS,21);
        c->hp_base=UNIT(MS,8)+0.55f*(lfo*UNIT(MS,18)+mod[4])+envelope_follow*UNIT(MS,42)+wheel[0]*UNIT(MS,58);
        c->hp_env=0.55f*UNIT(MS,20);
        // 0.6: PEAK reaches self-oscillation (about 2.0) at 2/3 of the knob, screams at the top
        c->res=3.0f*UNIT(MS,11);c->rhp=3.0f*UNIT(MS,9);
        c->lvl_add=envelope_follow*UNIT(MS,41)+mod[6];c->vol=UNIT(MS,39);
        c->level=fm_clampf(amp+c->lvl_add,0,1)*c->vol;
        if(esp_trigger&&esp_locked)detected_hz=(int)(esp_pitch+0.5f);
    }else if(k==1){
        c->d1=f*(float)(1<<VAL(SH,4))*0.5f;c->submode=VAL(SH,5);
        float pwm=VAL(SH,7)==1?lfo:1;
        c->pw_base=0.5f-0.46f*pwm*UNIT(SH,6);c->pw_env=VAL(SH,7)==2?0.46f*UNIT(SH,6):0;
        c->pw=c->pw_base-c->pw_env*amp;
        // 0.6: the IR3109's range (16 Hz .. 16 kHz over the knob, 10 octaves), the EG over the whole range,
        // KYBD 100 = one octave per octave; the 0.5 curve stopped near 3 kHz
        c->lp_base=0.04f+0.96f*UNIT(SH,8)+0.49f*lfo*UNIT(SH,19)+(note-60)*(1.0f/120)*UNIT(SH,11)+bend[1]*UNIT(SH,29);
        c->lp_env=UNIT(SH,10);
        c->res=5.2f*UNIT(SH,9);c->gate_vca=VAL(SH,20);c->vol=UNIT(SH,23);
        c->level=(VAL(SH,20)?gate:amp)*c->vol;
    }else{
        static const uint8_t cut[]={28,43,67,50,40,65,30,75,64,58,36,62};
        static const uint8_t wave[]={0,0,0,1,1,1,2,2,0,1,0,1};
        c->wave1=preset<12?wave[preset]:VAL(MAKER,13);
        c->g=coeff((preset<12?cut[preset]*0.01f:UNIT(MAKER,14))+amp*0.4f*UNIT(MAKER,22)+(VAL(MAKER,24)==1?pressure*0.35f:0));
        c->res=1.9f-1.82f*UNIT(MAKER,15);c->d1=f;c->level=amp*UNIT(MAKER,3)*UNIT(MAKER,23);
    }
    c->d1=fm_clampf(c->d1,0.00001f,0.44f);c->d2=fm_clampf(c->d2,0.00001f,0.44f);
}
// Bounded two-integrator resonator, evaluated twice per synthesis sample.
static float section(float x,float *s,float freq,float damp,int high){
    float hp=0;
    for(int i=0;i<2;i++){hp=x-s[0]-damp*s[1];s[1]=sat(s[1]+0.5f*freq*hp);s[0]+=0.5f*freq*s[1];}
    return high?hp+s[1]:s[0];
}
static float mono_out(int k,float n,float ext){
    Control *c=&ctrl[k];Mono *v=&mono[k];
    if(k<2){
        float amp=rc_env(&v->env,c);
        c->level=k==0?fm_clampf(amp+c->lvl_add,0,1)*c->vol:(c->gate_vca?c->gate:amp)*c->vol;
        if(k==1)c->pw=fm_clampf(c->pw_base-c->pw_env*amp,0.04f,0.96f);
        if(c->level<0.00001f&&!v->env.stage)return 0;
        float p=v->osc[0];v->osc[0]=wrap(p+c->d1);
        if(k==0){
            float q=v->osc[1];v->osc[1]=wrap(q+c->d2);
            float a=c->wave1==3?n:osc(p,c->d1,c->wave1,c->pw);
            float b=c->wave2==3?((p<0.5f)!=(q<0.5f)?1:-1):osc(q,c->d2,c->wave2==0?1:2,c->wave2==2?0.12f:0.5f);
            float mix=a*UNIT(MS,3)+b*UNIT(MS,7)+ext*UNIT(MS,32);
            // 0.6: both filters at twice the rate (the input held), EG2 on the cutoffs at every sample.
            // CHARACTER: LATE (OTA, 0.5's model) or EARLY (Korg35: harder diode feedback, more scream).
            float g=ota2x_coeff(c->lp_base+c->lp_env*amp),h=ota2x_coeff(c->hp_base+c->hp_env*amp);
            float drive=1.f+2.5f*UNIT(MS,MS_DRIVE),in=sat(mix*drive)*(1.f/drive)*(1.f+0.6f*UNIT(MS,MS_DRIVE));
            float out=0;int os=vco_governor?1:2;
            for(int r=0;r<os;r++){
                float hp=ota_pair(in,v->hp,h,c->rhp,1);
                float lp=VAL(MS,MS_FILTER)?ota_pair(sat(hp),v->filter,g,c->res,0)
                                         :ota_pair(soft(1.6f*hp),v->filter,g,c->res*0.92f,0)*1.25f;
                out+=lp;
            }
            return out*(os==2?0.5f:1.f)*c->level*1.9f;
        }
        // SH-101 / IR3109: four OTA one-poles with tanh at each stage, feedback from the fourth through the
        // back-to-back diodes, twice the rate. Bass falls with resonance as on the original; partly made up.
        float subinc=c->d1*(c->submode?0.25f:0.5f);v->osc[1]=wrap(v->osc[1]+subinc);
        float input=UNIT(SH,0)*osc(p,c->d1,1,0.5f)+UNIT(SH,1)*osc(p,c->d1,2,c->pw)+UNIT(SH,2)*osc(v->osc[1],subinc,2,c->submode==2?0.25f:0.5f)+n*UNIT(SH,3);
        float x=fm_clampf(c->lp_base+c->lp_env*amp,0,1.05f);
        float fc=fm_minf(16.f*fm_exp2f(10.f*x),15000.f),w=TAU*fc/44100.f,g=w/(1+w);
        float drive=0.9f+1.6f*UNIT(SH,SH_DRIVE),out=0,*f=v->filter;int os=vco_governor?1:2;
        if(os==1){w*=2;g=w/(1+w);}
        for(int r=0;r<os;r++){
            float u=soft(drive*0.7f*input-c->res*soft(f[3]));
            f[0]+=g*(u-soft(f[0]));f[1]+=g*(soft(f[0])-soft(f[1]));
            f[2]+=g*(soft(f[1])-soft(f[2]));f[3]+=g*(soft(f[2])-soft(f[3]));
            out+=f[3];
        }
        return out*(os==2?0.5f:1.f)*(1.f+0.22f*c->res)*c->level*(1.55f/drive+0.45f);
    }
    if(c->level<0.00001f)return 0;
    float p=v->osc[0];v->osc[0]=wrap(p+c->d1);
    float w=c->wave1==2?sinus(p):osc(p,c->d1,c->wave1==0?1:2,0.5f);
    return section(w,v->filter,c->g,c->res,0)*c->level;
}
static float organ_out(float vibrato){
    float out=0;int keyvoice=VAL(ORGAN,18);
    static const float mult[]={0.5f,1.5f,1,2,3,4,5,6,8};
    for(int i=0;i<POLY;i++){
        Tone *t=&tone[0][i];if(!t->used)continue;
        t->amp+=(t->gate-t->amp)*(t->gate?0.025f:0.00035f+0.05f*(1-UNIT(ORGAN,17))*(1-UNIT(ORGAN,17)));
        if(!t->gate&&t->amp<0.0002f){t->used=0;continue;}
        t->p=wrap(t->p+t->inc*0.5f*(1+vibrato*0.004f*UNIT(ORGAN,16)));
        float pos=t->p*512;int j=(int)pos;float *tab=organ_table[t->lower];
        float voice=tab[j]+(pos-j)*(tab[j+1]-tab[j]);
        if(!t->lower)voice+=sinus(t->p*2*mult[VAL(ORGAN,10)])*t->pluck*UNIT(ORGAN,11);
        if(keyvoice)voice=voice*t->pluck+(keyvoice==2?0.22f*osc(wrap(t->p*2),t->inc,1,0.5f)*t->pluck:0);
        t->pluck*=keyvoice?0.99986f:0.9994f;out+=voice*t->amp;
    }
    return out*UNIT(ORGAN,19);
}
static float maker_out(float vibrato,unsigned tick,float atk,float rel){
    float strings=divider_strings(atk,rel),poly=0,brilliance=0;int preset=VAL(MAKER,8);
    for(int i=0;i<POLY;i++){
        Tone *t=&tone[1][i];if(!t->used)continue;
        t->amp+=(t->gate-t->amp)*(t->gate?0.00013f+0.03f*(1-UNIT(MAKER,5))*(1-UNIT(MAKER,5))*(1-UNIT(MAKER,5)):0.00018f+0.03f*(1-UNIT(MAKER,6))*(1-UNIT(MAKER,6))*(1-UNIT(MAKER,6)));
        if(!t->gate&&t->amp<0.0002f){t->used=0;continue;}
        t->p=wrap(t->p+t->inc*(1+0.001f*vibrato));float saw=osc(t->p,t->inc,1,0.5f);
        if(!VAL(MAKER,11)||t->note<65){
            brilliance=fm_maxf(brilliance,maker_pressure[t->note]);
            float key=preset==0?sinus(t->p):preset==1?0.65f*sinus(t->p)+0.35f*saw:preset==2?osc(t->p,t->inc,2,0.27f):saw;
            poly+=key*(preset==3?t->amp:t->pluck*(t->gate?1:t->amp));
        }
        t->pluck*=0.9988f+0.00114f*UNIT(MAKER,10);
    }
    strings_lp+=(0.07f+0.8f*UNIT(MAKER,4))*(strings-strings_lp);poly_lp+=(0.04f+0.65f*UNIT(MAKER,9)+(VAL(MAKER,24)==4?0.26f*UNIT(MAKER,25)*fm_maxf(brilliance,channel_pressure)/127:0))*(poly-poly_lp);
    return (string_ensemble(strings_lp,tick)+poly_lp*UNIT(MAKER,2))*UNIT(MAKER,23);
}
static float esp_process(float in){
    float x=in*UNIT(MS,28)*3;
    esp_low+=(0.012f+0.48f*UNIT(MS,29)*UNIT(MS,29))*(x-esp_low);
    esp_band+=(0.03f+0.70f*UNIT(MS,30)*UNIT(MS,30))*(x-esp_low-esp_band);
    float abs=fm_fabsf(esp_band);envelope_follow+=(abs-envelope_follow)*(abs>envelope_follow?0.025f:0.002f);
    float threshold=0.001f+0.42f*UNIT(MS,31)*UNIT(MS,31);
    esp_trigger=envelope_follow>threshold*(esp_trigger?0.68f:1);
    esp_age+=1;esp_period+=1;
    if(!esp_trigger){esp_synced=0;esp_locked=0;}
    if(esp_band< -0.002f)esp_edge=1;
    if(esp_edge&&esp_band>0&&esp_prev<=0){
        float offset=esp_band/(esp_band-esp_prev);
        float period=esp_period+cross_offset-offset;
        if(esp_trigger&&esp_synced&&period>5&&period<850){
            float estimate=RATE/period;
            if(!esp_locked||fm_fabsf(estimate-esp_pitch)>esp_pitch*0.08f)esp_pitch=estimate;
            else esp_pitch+=0.45f*(estimate-esp_pitch);
            esp_age=0;esp_locked=1;
        }
        esp_synced=esp_trigger;esp_edge=0;esp_period=0;cross_offset=offset;
    }
    if(esp_locked&&esp_age>2400){esp_synced=0;esp_locked=0;}
    esp_prev=esp_band;return VAL(MS,38)?esp_band:x;
}
static float spring_out(float x){
    // Two springs, each a recirculating transit with its own loss, dispersion (the "drip": all-passes that
    // smear the upper partials over the round trip) and a slight difference so they beat. DECAY 0..100 gives
    // about 0.4 .. 5 s (the Type 4 long tank: 2.75-4 s); DAMPING darkens each pass.
    int16_t *buf[2]={spring_a,spring_b};static const int len[2]={SPRING_A,SPRING_B};float out=0;
    float loop=0.62f+0.355f*UNIT(SPRING,1);
    for(int k=0;k<2;k++){
        int ix=spring_ix[k];float old=buf[k][ix]*(1.0f/32768);
        tank_lp[k]+=(0.78f-0.62f*UNIT(SPRING,2)+0.04f*k)*(old-tank_lp[k]);
        float f=x*(k?0.9f:1.f)+tank_lp[k]*loop;
        for(int j=0;j<8;j++){float a=0.18f+0.66f*UNIT(SPRING,3)-j*0.012f-0.02f*k;float z=dispersion[k][j]-a*f;dispersion[k][j]=f+a*z;f=z;}
        buf[k][ix]=pcm(sat(f));spring_ix[k]=ix+1==len[k]?0:ix+1;out+=old;
    }return 0.6f*out;
}
// The modified unit has no measured maximum yet. This calibration scales the
// extra travel beyond 330 ms without changing the documented normal maximum.
// 0.7: the modification reaches 640 ms (Mario). MAX TIME 0..100 = 550..640 ms.
int vco_delay_limit(void){return 550+(VAL(DOD,5)*9)/10;}
// Tempo sync (master tempo): Off, 1/16, 1/8T, 1/8, 1/8., 1/4T, 1/4, 1/4., 1/2; halved while longer than the
// circuit allows (the stock circuit 330 ms, the modification its MAX TIME).
int vco_delay_ms(void){
    int knob=VAL(DOD,0);
    if(VAL(DOD,DOD_SYNC)){
        float ms=60000.f/(float)(bpm_base+VAL(DR,7))*sync_beats[VAL(DOD,DOD_SYNC)];
        int top=VAL(DOD,4)?vco_delay_limit():330;
        while(ms>top)ms*=0.5f;
        return ms<20?20:(int)ms;
    }
    if(!VAL(DOD,4))return 20+(310*knob)/100;
    if(knob<=60)return 20+(310*knob)/60;
    return 330+(vco_delay_limit()-330)*(knob-60)/40;
}
#include "bbd.inc"
typedef struct {float pole,drive,hiss,wow,flutter;} TapeSettings;
static void cassette(float *left,float *right,const TapeSettings *cfg){
    wow_phase=wrap(wow_phase+0.62f/RATE);flutter_phase=wrap(flutter_phase+6.8f/RATE);
    float shift=65+cfg->wow*sinus(wow_phase)+cfg->flutter*sinus(flutter_phase);
    float audio[]={*left,*right};
    for(int ch=0;ch<2;ch++){
        float magnetized=sat(audio[ch]*cfg->drive)/cfg->drive;
        cassette_lp[ch]+=cfg->pole*(magnetized-cassette_lp[ch]);
        tape_ring[ch][tape_write]=pcm(cassette_lp[ch]);
        float playback=read_ring(tape_ring[ch],255,tape_write,shift);
        float tape_noise=noise();cassette_noise[ch]+=0.32f*(tape_noise-cassette_noise[ch]);
        audio[ch]=playback+cfg->hiss*(tape_noise-cassette_noise[ch]);
    }
    tape_write=(tape_write+1)&255;*left=audio[0];*right=audio[1];
}
void vco_render(int32_t *lr,unsigned n,unsigned master){
    sends_update();
    registration_update();
    static unsigned divider;
    BbdControls delay=bbd_controls();
    float atk=1/(1+RATE*(0.0068f+1.15f*UNIT(MAKER,5)*UNIT(MAKER,5)*UNIT(MAKER,5)));
    float rel=1/(1+RATE*(0.008f+1.8f*UNIT(MAKER,6)*UNIT(MAKER,6)));
    float sh_period=RATE/(VAL(SH,SH_LFOSYNC)?tempo_hz(VAL(SH,SH_LFOSYNC)):0.1f*fm_exp2f(UNIT(SH,16)*8.228819f));
    TapeSettings tape={0.88f-0.73f*UNIT(DR,13),1+4*UNIT(DR,15),0.018f*UNIT(DR,14),41*UNIT(DR,16),5*UNIT(DR,17)};
    for(unsigned i=0;i<n;i+=2){
        if(running){if(step_left<=0)beat();step_left--;partner_clock(VAL(ORGAN,20));
            if(VAL(SH,25)==2&&--sh_clock_left<=0){clock_sh(sh_period);sh_clock_left+=sh_period;}if(gate_left>0&&--gate_left<=0)seq_gate=0;}
        if(!(divider++&15))for(int k=0;k<3;k++)control_tick(k);
        vib_phase=wrap(vib_phase+5.3f/RATE);
        float vib=sinus(vib_phase),random=noise(),acc=0;
        if(running&&VAL(ORGAN,20)&&pk.n){
            acc=partner_accompaniment();
            acc+=extra_voice();
            acc_gate*=0.99945f;chord_gate*=0.99925f;
        }
        float rhythm=partner_drums(random)*UNIT(ORGAN,21);
        float org=organ_out(vib);
        float arp=bravissimo_audio();
        float ext=esp_process(VAL(MS,40)?org+acc+rhythm+arp:arp);
        float partner_gain=VAL(ORGAN,43)?1.f:UNIT(ORGAN,37);
        float sr0=sr88_audio()*UNIT(SR,3),sr1=sr88_audio()*UNIT(SR,3);
        float poly_r,poly_l=poly800_audio(&poly_r);
        // 0.7: each source on its own sends (pedals, DOD, spring) and pan; with every send at 100 and the pan in
        // the middle the mix is the 0.6 one exactly.
        float v[SOURCES]={mono_out(0,random,ext),mono_out(1,random,0),dr110_audio()*UNIT(DR,3),0.5f*(sr0+sr1),
            org*UNIT(ORGAN,37),(acc+rhythm)*partner_gain,arp*UNIT(ORGAN,35)*2.8f,   // 0.8: the arp monitor +9 dB
           
            maker_out(vib,divider,atk,rel)+mono_out(2,random,0),ddm_audio()*0.8f,0.5f*(poly_l+poly_r)};
        float P=0,PD=0,dL=0,dR=0,D=0,DL=0,DR_=0,S=0,w=0,wd=0,ws=0;
        for(int s=0;s<SOURCES;s++){
            const SendGain *g=&send_gain[s];float x=v[s]*0.30f;
            P+=x*g->ped;PD+=x*g->ped*g->dod;dL+=x*g->l;dR+=x*g->r;D+=x*g->dod;DL+=x*g->dod*g->l;DR_+=x*g->dod*g->r;S+=x*g->spr;
            float a=fm_fabsf(x);send_env[s]+=(a-send_env[s])*0.002f;
            float ww=g->ped*send_env[s];w+=ww;wd+=ww*g->dod;ws+=ww*g->spr;
        }
        // the pedals' own sound (wet minus dry) belongs to the sources that go through them: its DOD and spring
        // shares follow those sources, weighted by how loud each is
        float Dp=w>1e-7f?wd/w:1,Sp=w>1e-7f?ws/w:1;
        pedals_tick(divider);
        float pl=P,pr=P;
        if(!VAL(PT9,FX_POSITION))pl=pr=pt9_process(P);
        if(!VAL(CS9,FX_POSITION))cs9_process(pl,&pl,&pr);
        float WL=pl-P,WR=pr-P;
        float p8_side=0.30f*0.5f*(poly_l-poly_r)*send_gain[S_P800].l;   // the Poly-800's chorus is stereo
        float echo_return=bbd_process(D+WL*Dp,&delay);
        float spring=spring_out((S+WL*Sp)*UNIT(SPRING,0)+.30f*rhythm*partner_gain*UNIT(ORGAN,42));
        float mixl=UNIT(DOD,2),mixr=UNIT(DOD,3);
        float left=dL+WL-mixl*(DL+WL*Dp)+(echo_return+0.65f*hiss_out[0])*mixl+spring+p8_side;
        float right=dR+WR-mixr*(DR_+WR*Dp)+(echo_return+0.65f*hiss_out[1])*mixr+spring-p8_side;
        // POST pedals: at the end, on what went through the pedals plus the echoes and the spring
        if(VAL(PT9,FX_POSITION)||VAL(CS9,FX_POSITION)){
            float mix=0.5f*(mixl+mixr),in=P-mix*PD+mix*echo_return+spring,y=in,yl,yr;
            if(VAL(PT9,FX_POSITION))y=pt9_process(y);
            yl=yr=y;
            if(VAL(CS9,FX_POSITION))cs9_process(y,&yl,&yr);
            left+=yl-in;right+=yr-in;
        }
        left=sat(left);right=sat(right);
        if(VAL(DR,12))cassette(&left,&right,&tape);
        master_gain+=(master*(1.0f/4096)-master_gain)*0.012f;
        lr[i*2]=(int32_t)((left+previous_l)*0.5f*master_gain*8310000);lr[i*2+1]=(int32_t)((right+previous_r)*0.5f*master_gain*8310000);
        if(i+1<n){lr[i*2+2]=(int32_t)(left*master_gain*8310000);lr[i*2+3]=(int32_t)(right*master_gain*8310000);}
        if(i+1<n){
            // The high-band innovation follows the direct level. The mono delay
            // and spring receive the downsampled signal as analogue bandwidth limits.
            float high=(sr0-sr1)*0.15f*master_gain*8310000;
            if(VAL(DR,12))high*=tape.pole*0.45f;
            float sd=send_gain[S_SR].dod;
            int32_t hl=(int32_t)(high*(1-UNIT(DOD,2)*sd)*send_gain[S_SR].l),hr=(int32_t)(high*(1-UNIT(DOD,3)*sd)*send_gain[S_SR].r);
            lr[i*2]=clamp(lr[i*2]+hl,-8388607,8388607);lr[i*2+1]=clamp(lr[i*2+1]+hr,-8388607,8388607);
            lr[i*2+2]=clamp(lr[i*2+2]-hl,-8388607,8388607);lr[i*2+3]=clamp(lr[i*2+3]-hr,-8388607,8388607);
        }
        previous_l=left;previous_r=right;
    }
}
