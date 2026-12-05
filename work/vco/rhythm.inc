// SPDX-License-Identifier: MPL-2.0
typedef struct {float b,a1,a2,x1,x2,y1,y2;} DrumBand;
static DrumBand dr_low,dr_high,dr_clap,sr_hat,sr_plate,sr_wire,sr_snap,sr_click;
static uint32_t dr_shift=1,dr_clock,sr_seed=137;
static float accent_env,metal_attack,metal_body,clap_burst,clap_room,sn_shell;
static float sr_body,sr_tick,sr_tail,sr_sn_tick,sr_tone_lp;
static int sr_age[4];
static void band_init(DrumBand *b,float hz_,float q,float rate){
    float w=TAU*hz_/rate,a=fm_sinf(w)/(2*q),norm=1/(1+a);
    b->b=a*norm;b->a1=-2*fm_cosf(w)*norm;b->a2=(1-a)*norm;
}
static float band_run(DrumBand *b,float x){
    float y=b->b*(x-b->x2)-b->a1*b->y1-b->a2*b->y2;
    b->x2=b->x1;b->x1=x;b->y2=b->y1;b->y1=y;return y;
}
static void rhythm_init(void){
    band_init(&dr_low,3450,6.05f,RATE);band_init(&dr_high,7120,6.05f,RATE);
    band_init(&dr_clap,910,1.15f,RATE);
    band_init(&sr_hat,11740,3.8f,44100);band_init(&sr_plate,11900,4.2f,44100);band_init(&sr_wire,11250,1.9f,44100);
    // 0.7: the middle the 0.6 board lacked (6-10 dB under the DR-110 between 150 Hz and 5 kHz)
    band_init(&sr_snap,1900,1.1f,44100);band_init(&sr_click,3300,1.6f,44100);
}
static void rhythm_hit(int kit,int lane,float vel){
    if(kit==0){
        if(lane==4)metal_attack=metal_body=vel;
        if(lane==5){clap_room=0;clap_burst=vel;}
        if(lane==1)sn_shell=vel;
    }else if(kit==1&&lane<4){
        sr_age[lane]=0;
        if(lane==0)sr_tick=vel;
        if(lane==1){sr_sn_tick=vel;sr_body=vel;}
        if(lane==3)sr_tail=vel;
    }
}
static float dr110_audio(void){
    Drums *d=&drums[0];float digital=0;
    dr_clock+=80000;
    unsigned clocks=dr_clock/RATE;dr_clock-=clocks*RATE;
    for(unsigned j=0;j<clocks;j++){
        unsigned bit=((dr_shift>>12)^(dr_shift>>17))&1;
        dr_shift=((dr_shift<<1)|bit)&0x3ffff;digital+=(dr_shift&1)?1:-1;
    }
    digital/=clocks;
    const float freqs[]={305,444,794,1136};
    float metal=0.36f*digital;
    for(int j=0;j<4;j++){d->metal[j]=wrap(d->metal[j]+freqs[j]/RATE);metal+=(d->metal[j]<0.5f?0.21f:-0.21f);}
    float high=band_run(&dr_high,metal),low=band_run(&dr_low,metal);
    float hats=high*(d->amp[2]+d->amp[3]+metal_attack+0.38f*metal_body)+low*d->amp[4]*0.55f;
    d->amp[2]*=0.99739f;d->amp[3]*=0.999702f;d->amp[4]*=0.999851f;
    metal_attack*=0.99652f;metal_body*=0.999768f;
    d->phase=wrap(d->phase+(59+48*d->pitch)/RATE);
    d->sn_phase=wrap(d->sn_phase+182.f/RATE);
    float bass=(sinus(d->phase)+0.13f*d->pitch)*d->amp[0];
    d->pitch*=0.988f;d->amp[0]*=0.99904f;
    float snare=0.5f*sinus(d->sn_phase)*sn_shell+0.78f*(digital-0.58f*d->prev_noise)*d->amp[1];
    d->prev_noise=digital;d->amp[1]*=0.99792f;sn_shell*=0.9988f;
    if(d->amp[5]>0.00005f){
        unsigned age=d->clap_age++;
        if(age==230||age==460||age==690)clap_burst=d->amp[5];
        if(age==690)clap_room=d->amp[5]*0.42f;
        clap_burst*=age<690?0.985f:0.9985f;clap_room*=0.99970f;
        if(age>22050)d->amp[5]=0;
    }
    float clap=2*band_run(&dr_clap,digital)*(clap_burst+clap_room);
    accent_env*=0.99826f;
    return (0.78f+0.35f*accent_env)*((bass+snare)*(1.5f-UNIT(DR,5))+hats*(0.5f+UNIT(DR,5))*2.2f+clap);
}
// Full-rate SR voice board. Reference recordings place the hat and plate
// noise above 11 kHz, beyond the Nyquist limit of the original 0.1 engine.
static float sr88_audio(void){
    Drums *d=&drums[1];sr_seed^=sr_seed<<13;sr_seed^=sr_seed>>17;sr_seed^=sr_seed<<5;
    float n=(int32_t)sr_seed*(1.f/2147483648.f);
    float hat=band_run(&sr_hat,n),plate=band_run(&sr_plate,n),wire=band_run(&sr_wire,n);
    float snap=band_run(&sr_snap,n),click=band_run(&sr_click,n);
    float pitch=81+32*d->pitch;d->phase=wrap(d->phase+pitch/44100);d->pitch*=0.9979f;
    float body=d->amp[0]*(sinus(d->phase)+0.16f*sinus(2*d->phase)+0.06f*sinus(3*d->phase))+0.18f*sr_tick+0.5f*sr_tick*click;
    sr_tick*=0.983f;d->amp[0]*=0.99937f;
    d->sn_phase=wrap(d->sn_phase+172.f/44100);
    float sn=sr_sn_tick*0.40f+0.42f*sr_body*(sinus(d->sn_phase)+0.5f*sinus(wrap(d->sn_phase*1.6f)))+2.0f*d->amp[1]*wire
            +1.6f*d->amp[1]*snap;
    sr_sn_tick*=0.99f;sr_body*=0.9987f;d->amp[1]*=0.9983f;
    float top=2.1f*hat*d->amp[2]+plate*(1.55f*d->amp[3]+0.12f*sr_tail)+0.55f*click*(d->amp[2]+0.6f*d->amp[3]);
    d->amp[2]*=0.99842f;d->amp[3]*=0.99966f;sr_tail*=0.99984f;
    float signal=body+sn+top;
    sr_tone_lp+=0.12f*(signal-sr_tone_lp);
    float tone=UNIT(SR,4);
    return 1.25f*(sr_tone_lp+(signal-sr_tone_lp)*(0.12f+0.88f*tone));
}
