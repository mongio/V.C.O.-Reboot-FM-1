// SPDX-License-Identifier: MPL-2.0
// SAD4096 topology: 4096 charge buckets advance one audio sample per clock
// cycle, giving 2048 stored samples. All loss and bleed values are voicing
// parameters of this model, pending measurements of the modified pedal.
enum { BBD_SAMPLES=2048 };
static int16_t buckets[BBD_SAMPLES] PLAT_POOL;
static unsigned bucket_head, air_counter;
static float bbd_phase, bbd_rate, held_charge, in1, in2, out1, out2;
static float prior_send, feedback_dc, return_audio;
static float air_low[2],air_band[2],air_motion[2],air_target[2];
static unsigned air_age[2];
typedef struct {float rate,input_pole,output_pole,feedback,stress,crowd,bleed;} BbdControls;
static BbdControls bbd_controls(void){
    float ms=(float)vco_delay_ms();
    float clock=2048000.f/ms;
    float stress=fm_clampf((ms-300.f)/300.f,0,1);
    // Two input poles and two reconstruction poles, increasingly dark as
    // sampling slows. Residual energy above half-clock folds into the return.
    float bandwidth=fm_minf(5400.f,clock*(0.39f-0.09f*stress));
    float pre=1-fm_expf(-TAU*bandwidth*1.35f/RATE);
    float post=1-fm_expf(-TAU*bandwidth/RATE);
    return (BbdControls){clock/RATE,pre,post,1.26f*UNIT(DOD,1),stress,
        stress*UNIT(DOD,6)*0.103f,stress*UNIT(DOD,7)*0.047f};
}
static float bbd_air(float white){
    // Two independent, slowly shifting noise formants. The near and far bands
    // have different random swell times, so the bed never repeats as a loop.
    if(!(air_counter++&31)){
        for(int i=0;i<2;i++){
            if(!air_age[i]){
                air_target[i]=noise();air_age[i]=85+(unsigned)((noise()+1)*130);
            }
            air_age[i]--;air_motion[i]+=0.018f*(air_target[i]-air_motion[i]);
        }
    }
    float a=0.135f+0.060f*air_motion[0], b=0.342f+0.110f*air_motion[1];
    air_low[0]+=a*air_band[0];
    air_band[0]+=a*(white-air_low[0]-0.64f*air_band[0]);
    air_low[1]+=b*air_band[1];
    air_band[1]+=b*(white-air_low[1]-0.62f*air_band[1]);
    return air_band[0]*(0.8f+0.65f*air_motion[1])+air_band[1]*(0.62f+0.47f*air_motion[0])+0.13f*white;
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
    if(c->stress>0){
        artifacts=c->crowd*bbd_air(noise());
        // Clock leakage bypasses the reconstruction filter. No whine is mixed
        // above the internal Nyquist limit during a sudden time change.
        if(bbd_rate<0.49f)artifacts+=c->bleed*sinus(bbd_phase);
    }
    return_audio=out2+artifacts;
    return return_audio;
}
