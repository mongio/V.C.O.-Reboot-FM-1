// SPDX-License-Identifier: MPL-2.0
// Integer top-octave divisions of a shared nominal 2 MHz clock. The counters
// run even when all key contacts are open. Phase and octave relationships are
// independent of the order in which the keys were pressed.
static const unsigned tos_div[12]={478,451,426,402,379,358,338,319,301,284,268,253};
static uint32_t tos_ticks[12], master_remainder;
static float divider_scale[128];
typedef struct { uint8_t note,gate; float level; } StringContact;
static StringContact contacts[61];
static int contact_count;
static float mod_fast,bright_z1,bright_z2,delay_filter[4],delay_taps[3];
static void strings_init(void){
    for(int n=0;n<128;n++)divider_scale[n]=(float)(1u<<(n/12))/(512.f*tos_div[n%12]);
}
static void strings_key(int note,int on){
    for(int i=0;i<contact_count;i++)if(contacts[i].note==note){contacts[i].gate=on;return;}
    if(!on)return;
    if(contact_count==61){
        for(int i=0;i<61;i++)if(!contacts[i].gate){contacts[i]=(StringContact){note,1,0};return;}
        return;
    }
    contacts[contact_count++]=(StringContact){note,1,0};
}
static float divider_strings(float attack,float release){
    master_remainder+=2000000u;
    unsigned advance=master_remainder/RATE;master_remainder-=advance*RATE;
    for(int j=0;j<12;j++){
        tos_ticks[j]+=advance;
        if(tos_ticks[j]>=tos_div[j]*512)tos_ticks[j]-=tos_div[j]*512;
    }
    float sum=0;
    for(int i=0;i<contact_count;){
        StringContact *c=&contacts[i];
        c->level+=(c->gate-c->level)*(c->gate?attack:release);
        if(!c->gate&&c->level<0.00015f){contacts[i]=contacts[--contact_count];continue;}
        int n=c->note,pc=n%12;float p=wrap(tos_ticks[pc]*divider_scale[n]);
        float inc=2000000.f/RATE*divider_scale[n];
        if((!VAL(MAKER,11)||n<65)&&inc<0.48f){
            sum+=c->level*(UNIT(MAKER,0)*osc(p,inc,1,0.5f)
                +(inc<0.24f?UNIT(MAKER,1)*osc(wrap(p*2),inc*2,1,0.5f):0));
        }
        i++;
    }
    return sum;
}
static float string_ensemble(float x,unsigned tick){
    // A modulated 512-stage TDA1022: N/(2*fclock) seconds. Update the
    // slowly changing taps at 1/8 the internal audio rate.
    ensemble_phase=wrap(ensemble_phase+0.6f/RATE);
    mod_fast=wrap(mod_fast+6.f/RATE);
    if(!(tick&7)){
        for(int j=0;j<3;j++){
            float phase=(float)j/3;
            float clock=62500+8800*sinus(ensemble_phase+phase)+3700*sinus(mod_fast+phase);
            delay_taps[j]=256.f*RATE/clock;
        }
    }
    chorus[chorus_write]=pcm(x*0.22f);
    float wet=0;
    for(int j=0;j<3;j++)wet+=read_ring(chorus,511,chorus_write,delay_taps[j]);
    chorus_write=(chorus_write+1)&511;
    for(int j=0;j<4;j++){delay_filter[j]+=0.80f*(wet-delay_filter[j]);wet=delay_filter[j];}
    float mix=UNIT(MAKER,7);
    float signal=0.56f*x*(1-mix)+wet*mix;
    // PA876 output brilliance approximately changes the Q near 3 kHz.
    float g=0.313f,k=1.98f-1.42f*UNIT(MAKER,4);
    float a=1/(1+g*(g+k)),v1=a*(bright_z1+g*(signal-bright_z2)),v2=bright_z2+g*v1;
    bright_z1=2*v1-bright_z1;bright_z2=2*v2-bright_z2;
    return v2;
}
