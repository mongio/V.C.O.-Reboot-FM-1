// SPDX-License-Identifier: MPL-2.0
// SAD4096 topology: 4096 charge buckets advance one audio sample per clock
// cycle, giving 2048 stored samples. All loss and bleed values are voicing
// parameters of this model, pending measurements of the modified pedal.
enum { BBD_SAMPLES=2048 };
static int16_t buckets[BBD_SAMPLES] PLAT_POOL;
static unsigned bucket_head;
static float bbd_phase, bbd_rate, held_charge, in1, in2, out1, out2;
static float prior_send, feedback_dc, return_audio;
typedef struct {float rate,input_pole,output_pole,feedback,stress,hiss,bleed;} BbdControls;
static float hiss_corner;
static void hiss_tune(float corner);
static BbdControls bbd_controls(void){
    float ms=(float)vco_delay_ms();
    float clock=2048000.f/ms;
    float stress=fm_clampf((ms-300.f)/300.f,0,1);
    // Two input poles and two reconstruction poles, increasingly dark as
    // sampling slows. Residual energy above half-clock folds into the return.
    float bandwidth=fm_minf(5400.f,clock*(0.39f-0.09f*stress));
    float pre=1-fm_expf(-TAU*bandwidth*1.35f/RATE);
    float post=1-fm_expf(-TAU*bandwidth/RATE);
    // Hiss corner near half the clock: 2.2 kHz at 451 ms, as measured; brighter on short times.
    float corner=fm_clampf(0.5f*clock,1100.f,4800.f);
    if(fm_fabsf(corner-hiss_corner)>8.f){hiss_corner=corner;hiss_tune(corner);}
    // Level: 100 = about -44 dB below full scale, rising a little with the delay time.
    float hiss=0.024f*UNIT(DOD,6)*(0.75f+0.5f*stress);
    return (BbdControls){clock/RATE,pre,post,1.26f*UNIT(DOD,1),stress,
        hiss,stress*UNIT(DOD,7)*0.047f};
}
// 0.6: the duo's own recordings (track 05 and 08, the delay alone at the opening) give the hiss:
// flat from about 150 Hz to the half-clock corner, then a fall of about 24 dB per octave to 4 kHz, two
// uncorrelated sides, a level that rises with the repeats and wanders slowly (0.25-0.4 Hz).
// It replaces the 0.3-0.5 "crowd" formants, which had nothing of the machine.
typedef struct {float b0,b1,b2,a1,a2,z1[2],z2[2];} HissBiquad;
static HissBiquad hiss_lp[2];
static float hiss_hp[2],hiss_env,hiss_drift,hiss_drift_target,hiss_out[2];
static unsigned hiss_drift_age;
static uint32_t hiss_seed=0x2545F491u;
static void hiss_tune(float corner){
    static const float q[2]={0.5412f,1.3066f};   // fourth-order Butterworth: the measured fall to 4 kHz
    float w=TAU*corner/RATE,c=fm_cosf(w),sn=fm_sinf(w);
    for(int j=0;j<2;j++){
        HissBiquad *b=&hiss_lp[j];float alpha=sn/(2*q[j]),a0=1+alpha;
        b->b0=b->b2=(1-c)*0.5f/a0;b->b1=(1-c)/a0;b->a1=-2*c/a0;b->a2=(1-alpha)/a0;
    }
}
static void bbd_hiss(float level){
    // the slow wander: a new target every 2.5-4 s, approached gently
    if(!hiss_drift_age--){hiss_drift_target=noise();hiss_drift_age=(unsigned)(RATE*(3.2f+0.8f*noise()));}
    hiss_drift+=0.00003f*(hiss_drift_target-hiss_drift);
    float g=level*(0.40f+0.60f*fm_minf(1.f,3.5f*hiss_env))*(1.f+0.28f*hiss_drift);
    for(int ch=0;ch<2;ch++){
        hiss_seed^=hiss_seed<<13;hiss_seed^=hiss_seed>>17;hiss_seed^=hiss_seed<<5;
        float x=(int32_t)hiss_seed*(1.0f/2147483648.0f);
        hiss_hp[ch]+=0.043f*(x-hiss_hp[ch]);x-=hiss_hp[ch];          // ~150 Hz high-pass
        for(int j=0;j<2;j++){HissBiquad *b=&hiss_lp[j];
            float y=b->b0*x+b->z1[ch];b->z1[ch]=b->b1*x-b->a1*y+b->z2[ch];b->z2[ch]=b->b2*x-b->a2*y;x=y;}
        hiss_out[ch]=x*g;
    }
}
static float bbd_process(float input,const BbdControls *c){
    if(bbd_rate==0)bbd_rate=c->rate;
    bbd_rate+=0.002f*(c->rate-bbd_rate);
    feedback_dc+=0.0043f*(return_audio-feedback_dc);
    float loop=c->feedback*(return_audio-feedback_dc);
    // Offset soft clipping in the feedback amplifier, followed by AC coupling.
    float send=sat(input+loop+0.085f)-sat(0.085f);
    in1+=c->input_pole*(send-in1);in2+=c->input_pole*(in1-in2);
    bbd_phase+=bbd_rate;
    while(bbd_phase>=1.f){
        bbd_phase-=1.f;
        held_charge=buckets[bucket_head]*(1.f/32768.f);
        // Locate each clock edge between the last two processing frames.
        float sample=in2+(prior_send-in2)*(bbd_phase/bbd_rate);
        buckets[bucket_head]=pcm(sample);bucket_head=(bucket_head+1)&(BBD_SAMPLES-1);
    }
    prior_send=in2;
    out1+=c->output_pole*(held_charge-out1);out2+=c->output_pole*(out1-out2);
    float artifacts=0;
    // Clock leakage bypasses the reconstruction filter. No whine is mixed
    // above the internal Nyquist limit during a sudden time change.
    if(c->stress>0&&bbd_rate<0.49f)artifacts=c->bleed*sinus(bbd_phase);
    float a=fm_fabsf(out2);hiss_env+=(a-hiss_env)*(a>hiss_env?0.004f:0.00015f);
    bbd_hiss(c->hiss);
    // A little of the hiss goes round the loop, as in the pedal; the rest is added per side.
    return_audio=out2+artifacts+0.35f*(hiss_out[0]+hiss_out[1]);
    return return_audio;
}
