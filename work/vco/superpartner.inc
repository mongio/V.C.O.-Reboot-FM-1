// SPDX-License-Identifier: MPL-2.0
// Rhythmic transcriptions are reconstructions. Extra Men registrations follow
// the Professional 110 owner's manual. Bits run from the downbeat (bit 0).
enum { WAH=1, TRUMPETS=2, TROMBONE=4, PIANO=8, BANJO=16 };
typedef struct {
    uint8_t steps, subdivisions, registration;
    uint32_t kick, snare, hat, open_hat, bass, fifth, chord, extra;
} PartnerStyle;
static const PartnerStyle partner_styles[]={
    {0}, // off
    {16,4,WAH,       0x4141,0x1084,0x5555,0x0800,0x4141,0x4100,0x2492,0x4294}, // bossa nova
    {16,4,TROMBONE|TRUMPETS,0x8585,0x4824,0xdddd,0x2020,0x8181,0x8100,0x4a4a,0x9248}, // samba
    {16,4,WAH,       0x1111,0x1010,0x5757,0x4040,0x4141,0x4040,0x5454,0x444c}, // cha cha
    {16,4,PIANO,     0x4101,0x1010,0x5555,0x0400,0x4101,0x4000,0x4444,0x4492}, // beguine
    {16,4,TRUMPETS,  0x4101,0x1248,0x5555,0x0040,0x4181,0x4100,0x2492,0x2488}, // rumba
    {16,4,TROMBONE|TRUMPETS,0x4921,0x2484,0x6db6,0x2000,0x4921,0x4800,0x9248,0x44a2}, // afro
    {16,4,WAH,       0x0501,0x1010,0x5555,0x4000,0x1515,0x1100,0x4444,0x5050}, // shake
    {24,6,WAH|TROMBONE|TRUMPETS,0x011001,0x040040,0x451451,0x100000,0x051051,0x050000,0x410410,0x110440}, // R&B
    {24,6,TRUMPETS,  0x041041,0x040040,0x451451,0x040040,0x041041,0x041000,0x040040,0x110410}, // swing
    {16,4,BANJO,     0x0101,0x1010,0x1111,0x1000,0x0101,0x0100,0x1010,0x5050}, // fox trot
    {24,6,PIANO,     0x011001,0x040040,0x555555,0x400000,0x011001,0x011000,0x104104,0x145145}, // slow rock
    {16,4,WAH,       0x0101,0xd1d0,0x1111,0x0010,0x0101,0x0100,0x1010,0x1014}, // march
    {16,4,TRUMPETS,  0x1511,0x8100,0x5151,0x0080,0x1511,0x1100,0x5050,0x8110}, // tango
    {18,6,TROMBONE|TRUMPETS,0x00001,0x01040,0x11451,0x10000,0x01001,0x01000,0x01040,0x11040}, // jazz waltz
    {12,4,TRUMPETS,  0x001,0x110,0x111,0,0x001,0,0x110,0x110} // waltz
};
static float partner_time,extra_env;
static unsigned partner_pos;
static int partner_last_style;
static float extra_phase[5];
// The chord played on the lower manual supplies the notes for the extra players.
static void partner_step(int style){
    const PartnerStyle *p=&partner_styles[style];
    uint32_t bit=1u<<partner_pos;
    if(bit&p->kick)vco_hit(2,0,.84f);
    if(bit&p->snare)vco_hit(2,1,.62f);
    if(bit&p->hat)vco_hit(2,2,.48f);
    if(bit&p->open_hat)vco_hit(2,3,.44f);
    if(lower_keys.n){
        if(bit&p->bass){
            int root=lower_keys.key[0];
            for(int i=1;i<lower_keys.n;i++)if(lower_keys.key[i]<root)root=lower_keys.key[i];
            acc_inc=hz[clamp(root-12+((bit&p->fifth)?7:0),0,127)]/RATE;
            acc_gate=1;
        }
        if(bit&p->chord)chord_gate=1;
        if(bit&p->extra)extra_env=1;
    }
    if(++partner_pos>=p->steps)partner_pos=0;
}
static void partner_clock(int style){
    if(style!=partner_last_style){
        partner_last_style=style;partner_pos=0;partner_time=0;
        acc_gate=chord_gate=extra_env=0;
    }
    if(!style)return;
    if(partner_time<=0){
        partner_step(style);
        partner_time+=RATE*60.f/((bpm_base+VAL(DR,7))*partner_styles[style].subdivisions);
    }
    partner_time--;
}
static float extra_voice(int style){
    if(!style||!VAL(ORGAN,40)||!VAL(ORGAN,41)||!lower_keys.n||extra_env<.00015f)return 0;
    unsigned reg=partner_styles[style].registration;
    float sum=0;
    for(int i=0;i<lower_keys.n&&i<5;i++){
        float p=extra_phase[i]=wrap(extra_phase[i]+hz[lower_keys.key[i]]/RATE);
        float fundamental=sinus(p),second=sinus(2*p),third=sinus(3*p);
        float voice=0;
        if(reg&WAH)voice+=.40f*fundamental+.52f*second*extra_env+.65f*third*(1-extra_env);
        if(reg&TRUMPETS)voice+=(fundamental+.48f*second+.32f*third)*(1-extra_env*.9f)*.8f;
        if(reg&TROMBONE)voice+=.55f*(sinus(acc_phase)+.36f*fundamental);
        if(reg&PIANO)voice+=fundamental+.48f*extra_env*third;
        if(reg&BANJO)voice+=.48f*fundamental+extra_env*(third+.48f*sinus(5*p));
        sum+=voice;
    }
    extra_env*=reg&(PIANO|BANJO)? .9991f:.99955f;
    return sum*.11f*extra_env*UNIT(ORGAN,41);
}
