// SPDX-License-Identifier: MPL-2.0
// Rhythmic transcriptions are reconstructions. Extra Men registrations follow
// the Professional 110 owner's manual. Bits run from the downbeat (bit 0).
enum { WAH=1, TRUMPETS=2, TROMBONE=4, PIANO=8, BANJO=16 };
typedef struct {
    uint8_t steps, subdivisions, registration;
    uint32_t kick, snare, hat, open_hat, bass, fifth, chord, extra;
    uint32_t bongo, bell, clave;      // 0.8: the rest of the SuperPartner's percussion group
} PartnerStyle;
// One bar per rhythm (no published Farfisa pattern data: the rhythm ROM is a custom SGS mask). Lanes: bass drum,
// snare, short cymbal, long cymbal, bass, bass on the chord's top note, chords, Extra Men, then (0.8) bongo,
// cow bell and claves. The owner's manual names the percussion group: drum, bongo, cow bell, snare drum, claves,
// cymbal. Extra Men registrations follow the Professional 110 owner's manual.
#ifdef __wasm__
#define SP_ROM
#else
#define SP_ROM const
#endif
static SP_ROM PartnerStyle partner_styles[]={
    {0}, // off
    {16,4,WAH,0x4141,0x0,0x5555,0x0,0x4141,0x4100,0x1224,0x4444,0x0,0x0,0x2449}, // bossa nova
    {16,4,TROMBONE|TRUMPETS,0x909,0x5444,0xffff,0x4040,0x909,0x900,0x4a4a,0x5151,0x0,0x2525,0x0}, // samba
    {16,4,WAH,0x101,0x1010,0x5555,0x1010,0x141,0x100,0x5444,0x1511,0x5440,0x1111,0x0}, // cha cha
    {16,4,PIANO,0x141,0x1010,0x5555,0x0,0x101,0x100,0x5050,0x1149,0x4404,0x0,0x248}, // beguine
    {16,4,TRUMPETS,0x109,0x0,0x5555,0x0,0x909,0x900,0x4444,0x4848,0x4444,0x0,0x1449}, // rumba
    {16,4,TROMBONE|TRUMPETS,0x449,0x0,0x6d6d,0x4040,0x449,0x440,0x441,0x2549,0x9090,0x1111,0x0}, // afro
    {16,4,WAH,0x5151,0x1010,0x5555,0x0,0x5151,0x5100,0x1010,0x4444,0x0,0x0,0x0}, // shake
    {24,6,WAH|TROMBONE|TRUMPETS,0x1401,0x40040,0x451451,0x0,0x11011,0x11000,0x40040,0x410410,0x0,0x0,0x0}, // rhythm & blues
    {24,6,TRUMPETS,0x41041,0x400000,0x441441,0x0,0x41041,0x40040,0x40040,0x400400,0x0,0x0,0x0}, // swing
    {16,4,BANJO,0x101,0x1010,0x1111,0x0,0x101,0x100,0x1010,0x1010,0x0,0x0,0x0}, // fox trot
    {24,6,PIANO,0x1401,0x40040,0x555555,0x0,0x1401,0x1000,0x554554,0x554554,0x0,0x0,0x0}, // slow rock
    {16,4,WAH,0x101,0x7454,0x0,0x101,0x1111,0x1010,0x4444,0x1111,0x0,0x0,0x0}, // march
    {16,4,TRUMPETS,0x1919,0x4040,0x1111,0x0,0x1919,0x1010,0x1111,0x909,0x0,0x0,0x0}, // tango
    {18,6,TROMBONE|TRUMPETS,0x1,0x1040,0x11441,0x0,0x1041,0x1000,0x10410,0x10400,0x0,0x0,0x0}, // jazz waltz
    {12,4,TRUMPETS,0x1,0x110,0x111,0x0,0x1,0x0,0x110,0x110,0x0,0x0,0x0}, // waltz
};
static void brav_step(int style,int pos,float step_len);
static unsigned brav_idx,brav_slot,brav_duet;
static float partner_time,extra_env,step_len=RATE/8.f,partner_lamp;
static unsigned partner_pos,partner_pos2,partner_waiting,partner_bar;
static int partner_last_style,partner_mode;
static unsigned partner_tick,partner_second;
static float men_env[5],accordion_gap;
static unsigned partner_reg;                  // the Extra Men now playing (0.8: both rhythms' when two are pressed)
static float brass_phase[5],extra_phase[5],wah_sweep,wah_lp,wah_bp;
// 0.8: the chord the SuperPartner plays. It follows the lower manual; with START "Hold" (KEY and CONTINUOUS both
// up on the original) it keeps the last chord after the keys are let go, "repeating the chord" (owner's manual).
static Held pk;
float vco_partner_lamp(void){return partner_lamp;}
// The accompaniment's voices: BASS (the pedal tone: round, sustained) and BASS GUITAR ("the sharp stroke and
// sustain of a bass guitar": a sawtooth through a closing filter); CHORDS shaped like the Partner's chord
// modulator (a quick rise, held for the step, a short tail) or, Chord style "Percussive", struck and decaying.
static float bass_env,bass_pluck,bass_lp,bass_saw,chord_hold,chord_env,chord_click,chord_age,accordion_lfo,chord_rise;
static int partner_root(void){
    int root=pk.key[0];
    for(int i=1;i<pk.n;i++)if(pk.key[i]<root)root=pk.key[i];
    return root;
}
static int partner_top(void){
    int top=pk.key[0];
    for(int i=1;i<pk.n;i++)if(pk.key[i]>top)top=pk.key[i];
    return top;
}
// START (0.8, the owner's manual): 0 Continuous - the percussion runs on its own; 1 Key + Continuous - starts on the
// first key (on the beat or the upbeat) and runs on; 2 Key - starts on the first key, always on the beat, stops
// when the chord is let go; 3 Hold - starts on the first key and repeats the chord after it is let go.
enum { START_CONT, START_KEYCONT, START_KEY, START_HOLD };
// Latch on the actual key event, even when several events share an audio block.
// Partial releases must not thin the chord one finger at a time in HOLD.
static void partner_on(void){
    if(running && VAL(ORGAN,SP_START)==START_HOLD)pk=lower_keys;
}
static int partner_ready(void){return VAL(ORGAN,SP_START)==START_CONT||!partner_waiting;}
static void partner_keys(void){
    int mode=VAL(ORGAN,SP_START);
    if(mode!=START_HOLD){if(lower_keys.n)pk=lower_keys;else pk.n=0;}
    else if(lower_keys.n && (!pk.n||partner_mode!=mode))pk=lower_keys;
}
// ---- 0.8 percussion group (ADD PERCUSSION) ------------------------------------------------------------------
// Voices after the Farfisa Partner 14S rhythm board (250 RSE service manual): bridged-T oscillators struck by a
// pulse for the drum (55 Hz), bongo (250 Hz) and the wood (claves, higher than the Partner's 650 Hz blocks);
// noise from a zener through LC resonators for the snare (brush) and the cymbal, the cymbal short or long;
// an accent on the first beat of the bar. The cow bell, which the Partner lacks: two detuned squares, filtered.
typedef struct {float amp[7],ph[5],click;DrumBand sn,cy1,cy2,bell;int ready;float lp;} PartnerKit;
static PartnerKit pkit;
static float skin,brush,wood;
static void transient_reset(void){skin=brush=wood=0;}

enum { PK_KICK, PK_SNARE, PK_CYS, PK_CYL, PK_BONGO, PK_BELL, PK_CLAVE };
static void partner_hit(int v,float s){
    if(v==PK_SNARE)brush=s;
    if(v==PK_KICK){skin=s;pkit.ph[0]=0;pkit.click=s;}
    if(v==PK_BONGO){wood=s;pkit.ph[1]=0;}
    if(v==PK_CLAVE)pkit.ph[2]=0;
    if(v==PK_CYL)pkit.amp[PK_CYS]=0;
    pkit.amp[v]=s;
}
static float partner_drums(float n){
    if(!pkit.ready){
        band_init(&pkit.sn,5200,0.9f,RATE);band_init(&pkit.cy1,6200,3.f,RATE);band_init(&pkit.cy2,8400,3.f,RATE);
        band_init(&pkit.bell,700,2.2f,RATE);pkit.ready=1;
    }
    float *a=pkit.amp,out=0;
    if(a[PK_KICK]>0.0001f){pkit.ph[0]=wrap(pkit.ph[0]+(55.f+skin*28.f)/RATE);out+=1.15f*sinus(pkit.ph[0])*a[PK_KICK];a[PK_KICK]*=0.99975f;}
    out+=0.35f*pkit.click*n;pkit.click*=0.8f;
    if(a[PK_BONGO]>0.0001f){pkit.ph[1]=wrap(pkit.ph[1]+(250.f+wood*44.f)/RATE);out+=(.62f*sinus(pkit.ph[1])+.18f*wood*sinus(1.0f+2*pkit.ph[1]))*a[PK_BONGO];a[PK_BONGO]*=0.99935f;}
    if(a[PK_CLAVE]>0.0001f){pkit.ph[2]=wrap(pkit.ph[2]+2450.f/RATE);out+=0.42f*sinus(pkit.ph[2])*a[PK_CLAVE];a[PK_CLAVE]*=0.9985f;}
    if(a[PK_BELL]>0.0001f){
        pkit.ph[3]=wrap(pkit.ph[3]+545.f/RATE);float p2=pkit.ph[4]=wrap(pkit.ph[4]+(545.f*1.4954f)/RATE);
        float sq=(pkit.ph[3]<0.5f?0.5f:-0.5f)+(p2<0.5f?0.5f:-0.5f);
        out+=0.9f*band_run(&pkit.bell,sq)*a[PK_BELL];a[PK_BELL]*=0.99955f;
    }
    // Short excitation of drum head and wire before the long noise tail.
    if(brush>.0001f){pkit.lp+=.055f*brush*n;out+=.30f*brush*n;brush*=.993f;}
    skin*=.993f;wood*=.995f;
    float sn=band_run(&pkit.sn,n);
    if(a[PK_SNARE]>0.0001f){out+=1.05f*sn*a[PK_SNARE];a[PK_SNARE]*=0.99955f;}
    float cy=band_run(&pkit.cy1,n)+0.7f*band_run(&pkit.cy2,n);
    if(a[PK_CYS]+a[PK_CYL]>0.0001f){out+=0.55f*cy*(a[PK_CYS]+a[PK_CYL]);a[PK_CYS]*=0.99945f;a[PK_CYL]*=0.99992f;}
    // VOLUME/BALANCE on the panel: volume (Rhythm level) and TONE of the percussion group, dark .. bright
    pkit.lp+=0.28f*(out-pkit.lp);
    if(!VAL(ORGAN,SP_PERC))return 0;
    return 0.52f*(pkit.lp+(out-pkit.lp)*(0.2f+1.6f*UNIT(ORGAN,SP_TONE)));   // the 0.7 drums' loudness
}
// A shared 12 pulses per quarter grid covers both sixteenth and sextuplet
// styles exactly. 144 pulses wrap at the LCM of 3/4 and 4/4 (12 quarters).
// partner_time is a remainder in BPM-scaled samples, exact at integer tempos.
static void partner_clear_extra(void){
    for(int i=0;i<5;i++)men_env[i]=0;
    partner_reg=0;extra_env=wah_sweep=wah_bp=wah_lp=0;
}
static void partner_clear_keys(void){
    acc_gate=bass_env=bass_pluck=bass_saw=bass_lp=0;
    chord_gate=chord_env=chord_click=chord_age=chord_hold=chord_rise=0;
    partner_clear_extra();
}
static void partner_reset_lines(void){
    brav_idx=brav_slot=brav_duet=0;brav[3].hold=0;
    for(int i=0;i<3;i++){brav_led[i]=0;brav[i].hold=0;}
}
static void partner_reset(void){
    partner_time=partner_tick=partner_bar=partner_pos=partner_pos2=partner_second=0;
    partner_lamp=0;partner_last_style=partner_mode=0;partner_waiting=1;
    transient_reset();pk.n=0;partner_clear_keys();partner_reset_lines();
    __builtin_memset(&pkit,0,sizeof pkit);
}
static unsigned partner_mask(const PartnerStyle *p,unsigned b){
    return (b&p->kick?1u:0)|(b&p->snare?2u:0)|(b&p->hat?4u:0)|
           (b&p->open_hat?8u:0)|(b&p->bongo?16u:0)|(b&p->bell?32u:0)|(b&p->clave?64u:0);
}
static void partner_step(int style){
    const PartnerStyle *p=&partner_styles[style];
    unsigned second=VAL(ORGAN,SP_RHYTHM2);
    if(second>=sizeof(partner_styles)/sizeof(*p)||second==(unsigned)style)second=0;
    const PartnerStyle *q=&partner_styles[second];
    unsigned grid=12/p->subdivisions,grid2=second?12/q->subdivisions:1;
    unsigned pos=partner_tick/grid%p->steps;
    unsigned pos2=second?partner_tick/grid2%q->steps:0;
    unsigned b=partner_tick%grid?0:1u<<pos;
    unsigned b2=(!second||partner_tick%grid2)?0:1u<<pos2;
    if(++partner_tick==144)partner_tick=0;
    if(partner_second!=second){partner_second=second;partner_pos2=second?pos2:0;}
    if(!(b|b2))return;
    if(b)partner_pos=(pos+1)%p->steps;
    if(b2)partner_pos2=(pos2+1)%q->steps;
    if(b==1)partner_bar++;
    if(b==1||b2==1)partner_lamp=1;
    if(VAL(ORGAN,SP_PERC)){
        unsigned a=partner_mask(p,b),c=partner_mask(q,b2);
        // Coincident strikes merge. A secondary downbeat never accents an
        // unrelated hit in the other pattern.
        unsigned accent=(b==1?a:0)|(b2==1?c:0);
        static const float level[7]={.9f,.7f,.5f,.5f,.8f,.6f,.7f};
        for(int v=0;v<7;v++)if((a|c)&(1u<<v))
            partner_hit(v,level[v]*(accent&(1u<<v)?1.f:.8f));
    }
    if(!pk.n)return;
    float quarter=RATE*60.f/(bpm_base+VAL(DR,7));
    step_len=quarter/p->subdivisions;
    if(((b&p->bass)||(b2&q->bass))&&VAL(ORGAN,SP_BASS)){
        // One bass voice: primary wins if both issue an event on this pulse.
        int high=(b&p->bass)?(b&p->fifth)!=0:(b2&q->fifth)!=0;
        int root=partner_root(),note=root;
        if(high){note=partner_top();while(note-root>12)note-=12;if(note==root)note=root+7;}
        acc_inc=hz[clamp(note-12-(root>=60?12:0),0,127)]/RATE;
        acc_gate=1;bass_env=1;bass_pluck=1;
    }
    if((b&p->chord)||(b2&q->chord)){
        int perc=VAL(ORGAN,SP_STYLE)==2;
        float len=(b&p->chord)?step_len:quarter/q->subdivisions;
        chord_gate=1;chord_env=1;chord_click=perc;chord_age=0;chord_rise=0;
        chord_hold=len*(perc?.4f:1.6f);
        // Place the first reed on the beat. Leave room before the actual
        // next chord, including mixed meters just one 12th of a beat apart.
        float window=chord_hold;
        for(unsigned j=0;j<5;j++){
            unsigned t=partner_tick+j;
            if((t%grid==0 && p->chord&(1u<<(t/grid%p->steps))) ||
               (second && t%grid2==0 && q->chord&(1u<<(t/grid2%q->steps)))){
                float span=quarter*((j+1)/12.f);
                if(span<window)window=span;
                break;
            }
        }
        accordion_gap=.70f*window/(pk.n>5?4:pk.n>1?pk.n-1:1);
        if(accordion_gap>.09f*RATE)accordion_gap=.09f*RATE;
    }
    unsigned fired=(b&p->extra?p->registration:0)|(b2&q->extra?q->registration:0);
    if(fired){
        for(int i=0;i<5;i++)if(fired&(1u<<i))men_env[i]=1;
        if(fired&WAH)wah_sweep=0;
        extra_env=1;partner_reg|=fired;
    }
    if(b)brav_step(style,(int)pos,step_len);
}
static void partner_clock(int style){
    if((unsigned)style>=sizeof(partner_styles)/sizeof(*partner_styles))style=0;
    int mode=VAL(ORGAN,SP_START);
    if(!style){
        if(partner_last_style||pk.n)partner_reset();
        return;
    }
    int first=!partner_last_style;
    if(style!=partner_last_style){
        partner_last_style=style;
        // Switching a live rhythm retains the beat instead of injecting
        // an extra downbeat at the arbitrary instant of the control change.
        partner_reset_lines();partner_clear_extra();
        if(first)partner_waiting=1;
    }
    partner_keys();
    if(mode!=partner_mode && mode!=START_CONT && !pk.n)partner_waiting=1;
    partner_mode=mode;
    partner_lamp*=.9997f;
    if(!pk.n && (bass_env||chord_env||extra_env))partner_clear_keys();
    if(mode==START_KEY&&!lower_keys.n){
        if(!partner_waiting){partner_waiting=1;partner_lamp=0;partner_reset_lines();}
        return;
    }
    if(partner_waiting){
        if(mode!=START_CONT&&!pk.n)return;
        partner_waiting=0;partner_pos=partner_pos2=partner_tick=0;partner_time=0;
        partner_reset_lines();
    }
    if(partner_time<=0){
        partner_step(style);
        partner_time+=RATE*5;
    }
    partner_time-=bpm_base+VAL(DR,7);
}
// One sample of bass + chords
static float partner_accompaniment(void){
    int type=VAL(ORGAN,SP_BASS);float out=0;
    acc_phase=wrap(acc_phase+acc_inc);
    if(type&1)out+=bass_env*(sinus(acc_phase)+0.22f*sinus(2*acc_phase))*0.72f;   // BASS: the pedal voice
    if(type&2){                                                                   // BASS GUITAR: plucked
        float saw=2*acc_phase-1-blep(acc_phase,acc_inc);
        float cut=0.02f+0.30f*bass_pluck;bass_lp+=cut*(saw-bass_lp);bass_saw+=cut*(bass_lp-bass_saw);
        out+=bass_saw*bass_env*1.1f;
    }
    out*=UNIT(ORGAN,22);
    bass_env*=type&2?0.99975f:0.99962f;bass_pluck*=0.9965f;
    if(!VAL(ORGAN,23))chord_hold=chord_env=chord_click=0;
    else{
        float c=0;int acc_mode=VAL(ORGAN,SP_STYLE),perc=acc_mode==2;
        // ACCORDION (0.7, the 21/10/1981 recording): the left hand's chord tones enter one after another from the
        // lowest, up to 0.09 s apart, on a reed voice with a slow bellows tremolo
        if(acc_mode==1){chord_age++;accordion_lfo=wrap(accordion_lfo+5.6f/RATE);}
        for(int h=0;h<pk.n&&h<5;h++){
            acc_chord_phase[h]=wrap(acc_chord_phase[h]+hz[pk.key[h]]/RATE);
            float ph=acc_chord_phase[h];
            if(acc_mode==1){
                int rank=0;for(int j=0;j<pk.n&&j<5;j++)rank+=pk.key[j]<pk.key[h];
                float elapsed=chord_age-rank*accordion_gap;
                if(elapsed<=0)continue;
                float rise=elapsed<44.f?elapsed*(1.f/44.f):1.f;
                c+=rise*(sinus(ph)+0.5f*sinus(2*ph)+0.33f*sinus(3*ph)+0.22f*sinus(4*ph)+0.12f*sinus(5*ph))*(0.85f+0.15f*sinus(accordion_lfo));
            }else c+=sinus(ph)+0.35f*sinus(2*ph)+0.18f*sinus(4*ph);   // the lower manual's flutes 8' 4' 2'
        }
        // the Partner's chord modulator: about 4 ms up, held, then a short tail (not a hard gate)
        chord_rise+=(1-chord_rise)*(perc?1.f:0.012f);
        if(chord_hold>0)chord_hold--;else chord_env*=perc?0.9992f:0.993f;
        if(perc)chord_env*=0.99985f;
        float click=chord_click*0.6f*noise();chord_click*=0.985f;
        out+=(c*chord_env*chord_rise+click)*UNIT(ORGAN,23)*0.13f;
    }
    return out;
}
// The Extra Men. WHA WHA GUITAR (0.8): a bright plucked string through a band-pass that sweeps open on each
// stroke, as the VIP 202's automatic wha-wha (SN76131 band-pass, about 0.9 kHz at rest, triggered by the chord).
static float extra_voice(void){
    if(!partner_reg||!pk.n)return 0;
    // Keep envelopes independent, even when muted. A banjo stroke on the
    // second pattern must not articulate or truncate the primary brass.
    for(int i=0;i<5;i++)if(partner_reg&(1u<<i)){
        men_env[i]*=i>=3?.9991f:.99955f;
        if(men_env[i]<.00015f){men_env[i]=0;partner_reg&=~(1u<<i);}
    }
    extra_env=partner_reg!=0;
    if(!VAL(ORGAN,40)||!VAL(ORGAN,41)||!partner_reg)return 0;
    unsigned reg=partner_reg;
    float sum=0,wah=0;
    for(int i=0;i<pk.n&&i<5;i++){
        float inc=hz[pk.key[i]]/RATE,p=extra_phase[i]=wrap(extra_phase[i]+inc);
        float fundamental=sinus(p),second=sinus(2*p),third=sinus(3*p);
        float voice=0;
        if(reg&WAH)wah+=2*p-1-blep(p,inc);
        if(reg&TRUMPETS)voice+=(fundamental+.48f*second+.32f*third)*(1-men_env[1]*.9f)*.8f*men_env[1];
        if(reg&TROMBONE){
            // Do not borrow the bass phase: brass must work with BASS switched off.
            float t=brass_phase[i]=wrap(brass_phase[i]+inc*.5f);
            voice+=.55f*(sinus(t)+.36f*fundamental+.18f*sinus(3*t))*men_env[2];
        }
        if(reg&PIANO)voice+=(fundamental+.22f*second+.48f*men_env[3]*third)*men_env[3];
        if(reg&BANJO)voice+=(.48f*fundamental+men_env[4]*(third+.48f*sinus(5*p)+.31f*men_env[4]*sinus(7*p)))*men_env[4];
        sum+=voice;
    }
    if(reg&WAH){
        // the sweep: about 0.12 s from 380 Hz up to 1.9 kHz ("uaa"), then it stays open while the note dies
        wah_sweep+=(1-wah_sweep)*0.00038f;
        float fc=380.f*fm_exp2f(2.32f*wah_sweep),f=2*fm_sinf(3.14159265f*fc/RATE);
        float hp=wah-wah_lp-0.33f*wah_bp;wah_bp+=f*hp;wah_lp+=f*wah_bp;
        sum+=1.1f*wah_bp*men_env[0];
    }
    // p/f: the Extra Men's own volume (owner's manual), under EXTRA MEN
    return sum*.11f*UNIT(ORGAN,41)*(0.15f+1.5f*UNIT(ORGAN,SP_PF));
}
