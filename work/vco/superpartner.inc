// SPDX-License-Identifier: MPL-2.0
// Rhythmic transcriptions are reconstructions. Extra Men registrations follow
// the Professional 110 owner's manual. Bits run from the downbeat (bit 0).
enum { WAH=1, TRUMPETS=2, TROMBONE=4, PIANO=8, BANJO=16 };
typedef struct {
    uint8_t steps, subdivisions, registration;
    uint32_t kick, snare, hat, open_hat, bass, fifth, chord, extra;
} PartnerStyle;
// 0.6: one bar per rhythm, re-transcribed as the organ rhythm units of the time played them (no
// published Farfisa data: the SuperPartner's own diode matrix is in its service manual). Lanes:
// bass drum, snare/rim (clave on the Latin ones), closed cymbal, open cymbal, bass, bass on the fifth,
// chords, Extra Men. Extra Men registrations follow the Professional 110 owner's manual.
static const PartnerStyle partner_styles[]={
    {0}, // off
    {16,4,WAH,0x4141,0x2449,0x5555,0x0,0x4141,0x4100,0x1224,0x4444}, // bossa nova
    {16,4,TROMBONE|TRUMPETS,0x909,0x5444,0xffff,0x4040,0x909,0x900,0x4a4a,0x5151}, // samba
    {16,4,WAH,0x101,0x1511,0x5555,0x1010,0x141,0x100,0x5444,0x1511}, // cha cha
    {16,4,PIANO,0x141,0x1010,0x5555,0x0,0x101,0x100,0x5050,0x1149}, // beguine
    {16,4,TRUMPETS,0x109,0x1449,0x5555,0x0,0x909,0x900,0x4444,0x4848}, // rumba
    {16,4,TROMBONE|TRUMPETS,0x449,0x9090,0x6d6d,0x4040,0x449,0x440,0x441,0x2549}, // afro
    {16,4,WAH,0x5151,0x1010,0x5555,0x0,0x5151,0x5100,0x1010,0x4444}, // shake
    {24,6,WAH|TROMBONE|TRUMPETS,0x1401,0x40040,0x451451,0x0,0x11011,0x11000,0x40040,0x410410}, // rhythm & blues
    {24,6,TRUMPETS,0x41041,0x400000,0x441441,0x0,0x41041,0x40040,0x40040,0x400400}, // swing
    {16,4,BANJO,0x101,0x1010,0x1111,0x0,0x101,0x100,0x1010,0x1010}, // fox trot
    {24,6,PIANO,0x1401,0x40040,0x555555,0x0,0x1401,0x1000,0x554554,0x554554}, // slow rock
    {16,4,WAH,0x101,0x7454,0x101,0x0,0x1111,0x1010,0x4444,0x1111}, // march
    {16,4,TRUMPETS,0x1919,0x4040,0x1111,0x0,0x1919,0x1010,0x1111,0x909}, // tango
    {18,6,TROMBONE|TRUMPETS,0x1,0x1040,0x11441,0x0,0x1041,0x1000,0x10410,0x10400}, // jazz waltz
    {12,4,TRUMPETS,0x1,0x110,0x111,0x0,0x1,0x0,0x110,0x110}, // waltz
};
static void brav_step(int style,int pos,float step_len);
static float partner_time,extra_env,step_len=RATE/8.f;
static unsigned partner_pos,partner_pos2,partner_waiting;
static int partner_last_style;
static float extra_phase[5];
// The accompaniment's voices (0.6): BASS (the pedal tone: round, sustained) and BASS GUITAR (plucked,
// a sawtooth through a closing filter), CHORDS held for most of the step (organ staccato) or, with
// ADD PERCUSSION, struck and decaying; BALANCE sets bass against chords.
static float bass_env,bass_pluck,bass_lp,bass_saw,chord_hold,chord_env,chord_click,chord_age,accordion_lfo;
static int partner_root(void){
    int root=lower_keys.key[0];
    for(int i=1;i<lower_keys.n;i++)if(lower_keys.key[i]<root)root=lower_keys.key[i];
    return root;
}
// START KEY: the rhythm waits on its downbeat until the lower manual is played (then runs on)
static int partner_ready(void){return !VAL(ORGAN,SP_START)||!partner_waiting;}
static void partner_step(int style){
    const PartnerStyle *p=&partner_styles[style];
    uint32_t bit=1u<<partner_pos,mask=0;
    int second=VAL(ORGAN,SP_RHYTHM2);
    // Two tabs pressed together: the drums of both, each on its own bar length
    if(second&&second!=style){const PartnerStyle *q=&partner_styles[second];
        uint32_t b2=1u<<partner_pos2;
        mask=(b2&q->kick?1u:0)|(b2&q->snare?2u:0)|(b2&q->hat?4u:0)|(b2&q->open_hat?8u:0);
        if(++partner_pos2>=q->steps)partner_pos2=0;}
    mask|=(bit&p->kick?1u:0)|(bit&p->snare?2u:0)|(bit&p->hat?4u:0)|(bit&p->open_hat?8u:0);
    float accent=partner_pos==0?1.f:0.86f;
    if(mask&1)vco_hit(2,0,.84f*accent);
    if(mask&2)vco_hit(2,1,.62f*accent);
    if(mask&4)vco_hit(2,2,.48f*accent);
    if(mask&8)vco_hit(2,3,.44f);
    if(lower_keys.n){
        if((bit&p->bass)&&VAL(ORGAN,SP_BASS)){
            int root=partner_root();
            acc_inc=hz[clamp(root-12+((bit&p->fifth)?7:0)-(root>=60?12:0),0,127)]/RATE;
            acc_gate=1;bass_env=1;bass_pluck=1;
        }
        if(bit&p->chord){chord_gate=1;chord_env=1;chord_click=1;chord_age=0;chord_hold=step_len*(VAL(ORGAN,SP_PERC)?0.4f:1.6f);}
        if(bit&p->extra)extra_env=1;
        brav_step(style,(int)partner_pos,step_len);
    }
    if(++partner_pos>=p->steps)partner_pos=0;
}
static void partner_clock(int style){
    if(style!=partner_last_style){
        partner_last_style=style;partner_pos=partner_pos2=0;partner_time=0;
        acc_gate=chord_gate=extra_env=0;partner_waiting=1;
    }
    if(!style)return;
    if(VAL(ORGAN,SP_START)&&partner_waiting){
        if(!lower_keys.n)return;
        partner_waiting=0;partner_pos=partner_pos2=0;partner_time=0;
    }
    if(partner_time<=0){
        step_len=RATE*60.f/((bpm_base+VAL(DR,7))*partner_styles[style].subdivisions);
        partner_step(style);
        partner_time+=step_len;
    }
    partner_time--;
}
// One sample of bass + chords (the 0.5 sine bass and chord, now voiced as the panel's buttons)
static float partner_accompaniment(void){
    float bal=UNIT(ORGAN,SP_BALANCE),bass_gain=fm_minf(1.f,2.f*(1.f-bal)),chord_gain=fm_minf(1.f,2.f*bal);
    int type=VAL(ORGAN,SP_BASS);float out=0;
    acc_phase=wrap(acc_phase+acc_inc);
    if(type&1)out+=bass_env*(sinus(acc_phase)+0.22f*sinus(2*acc_phase))*0.72f;   // BASS: the pedal voice
    if(type&2){                                                                   // BASS GUITAR: plucked
        float saw=2*acc_phase-1-blep(acc_phase,acc_inc);
        float cut=0.02f+0.30f*bass_pluck;bass_lp+=cut*(saw-bass_lp);bass_saw+=cut*(bass_lp-bass_saw);
        out+=bass_saw*bass_env*1.1f;
    }
    out*=UNIT(ORGAN,22)*bass_gain;
    bass_env*=type&2?0.99975f:0.99962f;bass_pluck*=0.9965f;
    if(VAL(ORGAN,23)){
        float c=0;int acc_mode=VAL(ORGAN,SP_STYLE);
        // ACCORDION (0.7, the 21/10/1981 recording): the left hand's chord tones enter one after another from the
        // lowest, about 0.09 s apart, on a reed voice with a slow bellows tremolo
        if(acc_mode){chord_age++;accordion_lfo=wrap(accordion_lfo+5.6f/RATE);}
        for(int h=0;h<lower_keys.n&&h<5;h++){
            acc_chord_phase[h]=wrap(acc_chord_phase[h]+hz[lower_keys.key[h]]/RATE);
            float ph=acc_chord_phase[h];
            if(acc_mode){
                int rank=0;for(int j=0;j<lower_keys.n&&j<5;j++)rank+=lower_keys.key[j]<lower_keys.key[h];
                if(chord_age<(float)(rank+1)*0.09f*RATE)continue;
                c+=(sinus(ph)+0.5f*sinus(2*ph)+0.33f*sinus(3*ph)+0.22f*sinus(4*ph)+0.12f*sinus(5*ph))*(0.85f+0.15f*sinus(accordion_lfo));
            }else c+=sinus(ph)+0.35f*sinus(2*ph)+0.18f*sinus(4*ph);   // the lower manual's flutes 8' 4' 2'
        }
        if(chord_hold>0)chord_hold--;else chord_env*=VAL(ORGAN,SP_PERC)?0.9992f:0.993f;
        if(VAL(ORGAN,SP_PERC))chord_env*=0.99985f;
        float click=VAL(ORGAN,SP_PERC)?chord_click*0.6f*noise():0;chord_click*=0.985f;
        out+=(c*chord_env+click)*UNIT(ORGAN,23)*0.13f*chord_gain;
    }
    return out;
}
static float extra_voice(int style){
    if(!style||!VAL(ORGAN,40)||!VAL(ORGAN,41)||!lower_keys.n||extra_env<.00015f)return 0;
    unsigned reg=partner_styles[style].registration;
    // p-f: soft and dark .. loud and bright
    float pf=UNIT(ORGAN,SP_PF),bright=0.45f+0.9f*pf;
    float sum=0;
    for(int i=0;i<lower_keys.n&&i<5;i++){
        float p=extra_phase[i]=wrap(extra_phase[i]+hz[lower_keys.key[i]]/RATE);
        float fundamental=sinus(p),second=sinus(2*p)*bright,third=sinus(3*p)*bright;
        float voice=0;
        if(reg&WAH)voice+=.40f*fundamental+.52f*second*extra_env+.65f*third*(1-extra_env);
        if(reg&TRUMPETS)voice+=(fundamental+.48f*second+.32f*third*bright)*(1-extra_env*.9f)*.8f;
        if(reg&TROMBONE)voice+=.55f*(sinus(acc_phase)+.36f*fundamental);
        if(reg&PIANO)voice+=fundamental+.48f*extra_env*third;
        if(reg&BANJO)voice+=.48f*fundamental+extra_env*(third+.48f*sinus(5*p)*bright);
        sum+=voice;
    }
    extra_env*=reg&(PIANO|BANJO)? .9991f:.99955f;
    return sum*.11f*extra_env*UNIT(ORGAN,41)*(0.45f+0.9f*pf);
}
