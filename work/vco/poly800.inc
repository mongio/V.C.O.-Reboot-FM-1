// SPDX-License-Identifier: MPL-2.0
// Korg Poly-800 (1983) (0.6): eight voices of one DCO each, or four voices of two (DOUBLE). Each DCO adds the
// square or sawtooth of its 16', 8', 4' and 2' footages, as the divider chips do; the Poly-800's signature is
// its ONE 24 dB filter for all the voices, opened by one DEG that every new key restarts. Amplitude DEGs have
// six stages: attack, decay to the break point, slope to the sustain, release. Chorus, noise, chord memory, hold.
enum { P8_VOICES=8 };
typedef struct {int note,gate,used;float p1,p2,inc1,inc2;Env deg,deg2;float level,slope_target;} P8Voice;
static P8Voice p8[P8_VOICES];
static unsigned p8_next;
static float p8_f[4],p8_fenv,p8_mg,p8_mg_delay,p8_chorus_phase;
static int p8_fstage,p8_keys_down;
static int16_t p8_chorus[1024] PLAT_POOL;
static unsigned p8_cw;
static int8_t p8_chord[8];
static uint8_t p8_chord_n,p8_prev_chord_mem;
// DEG time for 0..31: about 1 ms .. 8 s, logarithmic as on the panel
static float p8_rate(int v){return 1.f-fm_expf(-1.f/(RATE*0.001f*fm_expf(v*0.29f)));}
// the six-stage generator: 1 attack, 2 decay to BREAK, 3 slope to SUSTAIN, 4 hold, 5 release
static float p8_deg(Env *e,int gate,int base){
    float brk=VAL(P800,base+2)*(1/31.f),sus=VAL(P800,base+4)*(1/31.f);
    if(!gate&&e->stage&&e->stage<5)e->stage=5;
    switch(e->stage){
    case 1:e->value+=(1.2f-e->value)*p8_rate(VAL(P800,base));if(e->value>=1){e->value=1;e->stage=2;}break;
    case 2:e->value+=(brk-e->value)*p8_rate(VAL(P800,base+1));if(fm_fabsf(e->value-brk)<0.01f)e->stage=3;break;
    case 3:e->value+=(sus-e->value)*p8_rate(VAL(P800,base+3));break;
    case 5:e->value-=e->value*p8_rate(VAL(P800,base+5));if(e->value<0.0002f){e->value=0;e->stage=0;}break;
    }
    return e->value;
}
static void p8_start(int note){
    int voices=(VAL(P800,3)?4:8)>>(vco_governor>1?2:vco_governor),v=-1;
    if(voices<1)voices=1;
    for(int i=0;i<voices;i++)if(p8[i].used&&p8[i].note==note){v=i;break;}
    if(v<0)for(int i=0;i<voices;i++)if(!p8[i].used){v=i;break;}
    if(v<0)v=p8_next++%voices;
    static const int interval[5]={0,3,4,5,7};
    P8Voice *x=&p8[v];
    x->note=note;x->gate=1;x->used=1;x->deg.stage=1;x->deg2.stage=1;
    // 16' = one octave under the key's 8'; OCTAVE low / mid / high moves each DCO by an octave (0.7)
    static const float oct[3]={0.5f,1,2};
    float base=hz[clamp(note,0,127)]/RATE*0.5f;
    x->inc1=base*oct[VAL(P800,42)];
    x->inc2=base*oct[VAL(P800,43)]*fm_exp2f((interval[VAL(P800,8)]+(VAL(P800,7)-3)*0.04f)/12.f);
    // the one filter DEG: MULTI restarts on every key, SINGLE only when no key was held
    if(VAL(P800,44)||p8_keys_down<=1)p8_fstage=1;
}
void p8_note(int note,int on){
    if(!on){
        for(int i=0;i<P8_VOICES;i++)if(p8[i].used&&p8[i].gate&&(p8[i].note==note||(VAL(P800,23)&&p8_chord_n)))
            if(!VAL(P800,22))p8[i].gate=0;
        if(p8_keys_down>0)p8_keys_down--;
        return;
    }
    if(VAL(P800,22))for(int i=0;i<P8_VOICES;i++)p8[i].gate=0;   // HOLD: a new key lets the held ones go
    p8_keys_down++;   // counted before the voices start, so SINGLE sees the first key as 1
    if(VAL(P800,23)&&p8_chord_n){for(int c=0;c<p8_chord_n;c++)p8_start(note+p8_chord[c]);}
    else p8_start(note);
}
// CHORD MEMORY: switching it on stores the notes held at that moment, relative to the lowest
static void p8_chord_memory(void){
    int on=VAL(P800,23);
    if(on&&!p8_prev_chord_mem){
        int low=128;p8_chord_n=0;
        for(int i=0;i<P8_VOICES;i++)if(p8[i].used&&p8[i].gate&&p8[i].note<low)low=p8[i].note;
        for(int i=0;i<P8_VOICES&&p8_chord_n<8;i++)if(p8[i].used&&p8[i].gate)p8_chord[p8_chord_n++]=(int8_t)(p8[i].note-low);
    }
    p8_prev_chord_mem=(uint8_t)on;
}
static float p8_dco(float p,float inc,int saw,int feet){
    float s=0;
    for(int f=0;f<4;f++)if(feet&(8>>f)){                   // bit 3 = 16', 2 = 8', 1 = 4', 0 = 2'
        float q=wrap(p*(float)(1<<f)),d=inc*(float)(1<<f);
        if(d>=0.45f)break;
        s+=saw?2*q-1-blep(q,d):(q<0.5f?1.f:-1.f)+blep(q,d)-blep(wrap(q+0.5f),d);
    }
    return s;
}
static float poly800_audio(float *right){
    p8_chord_memory();
    int any=0;for(int i=0;i<P8_VOICES;i++)if(p8[i].used){any=1;break;}
    if(!any&&p8_fenv<0.0001f){*right=0;return 0;}
    // MG with delay; its depth comes in after MG DELAY
    // MG: free (0.15-18.8 Hz) or on the master tempo (0.7)
    float mg_hz=VAL(P800,45)?(float)(bpm_base+VAL(DR,7))/(60.f*sync_beats[VAL(P800,45)]):0.15f+0.6f*VAL(P800,30);
    p8_mg=wrap(p8_mg+mg_hz/RATE);
    float mg=1-4*fm_fabsf(p8_mg-0.5f);
    int held=0;for(int i=0;i<P8_VOICES;i++)if(p8[i].used&&p8[i].gate)held=1;
    if(held)p8_mg_delay=fm_minf(1.f,p8_mg_delay+1.f/(RATE*(0.01f+0.12f*VAL(P800,31))));else p8_mg_delay=0;
    mg*=p8_mg_delay;
    float vib=fm_exp2f((mg*VAL(P800,32)*(2.f/15.f)+p8_bend*VAL(P800,34))*(1/12.f));
    // the one filter DEG (stages as the amp's; any held key keeps it up)
    Env fe={p8_fenv,p8_fstage};p8_fenv=p8_deg(&fe,held,24);p8_fstage=fe.stage;
    float sum=0;int top=0;
    int limit=(VAL(P800,3)?4:8)>>(vco_governor>1?2:vco_governor);
    for(int i=limit;i<P8_VOICES;i++)if(p8[i].gate)p8[i].gate=0;   // the governor: over the limit, released
    for(int i=0;i<P8_VOICES;i++){
        P8Voice *x=&p8[i];if(!x->used)continue;
        // DEG1 shapes DCO1, DEG2 shapes DCO2 (0.7: two generators, as on the panel)
        float a=p8_deg(&x->deg,x->gate,16),a2=VAL(P800,3)?p8_deg(&x->deg2,x->gate,36):0;
        if(!x->deg.stage&&(!VAL(P800,3)||!x->deg2.stage)){x->used=0;continue;}
        x->p1=wrap(x->p1+x->inc1*vib);x->p2=wrap(x->p2+x->inc2*vib);
        float s=p8_dco(x->p1,x->inc1*vib,!VAL(P800,0),VAL(P800,1))*VAL(P800,2)*(1/31.f)*a;
        if(VAL(P800,3))s+=p8_dco(x->p2,x->inc2*vib,!VAL(P800,4),VAL(P800,5))*VAL(P800,6)*(1/31.f)*a2;
        sum+=s;if(x->note>top)top=x->note;
    }
    sum+=noise()*VAL(P800,9)*(1/31.f)*0.5f*p8_fenv;
    // VCF: 24 dB, keyboard track from the highest note (0 / half / full), EG intensity, MG
    float cut=VAL(P800,12)*(1/99.f)+VAL(P800,15)*(1/31.f)*0.6f*p8_fenv+mg*VAL(P800,33)*(1/15.f)*0.15f
             +(top-60)*(1/120.f)*0.5f*VAL(P800,14);
    float fc=fm_minf(20.f*fm_exp2f(10.f*fm_clampf(cut,0,1)),9500.f),w=TAU*fc/RATE,g=w/(1+w);
    float k=VAL(P800,13)*(3.9f/15.f),u=soft(sum*0.35f-k*soft(p8_f[3]));
    p8_f[0]+=g*(u-soft(p8_f[0]));p8_f[1]+=g*(soft(p8_f[0])-soft(p8_f[1]));
    p8_f[2]+=g*(soft(p8_f[1])-soft(p8_f[2]));p8_f[3]+=g*(soft(p8_f[2])-soft(p8_f[3]));
    float out=p8_f[3]*(1+0.25f*k)*UNIT(P800,11)*1.6f;
    // the chorus: one BBD line, swept, out of phase on the two sides
    if(VAL(P800,10)){
        p8_chorus_phase=wrap(p8_chorus_phase+0.55f/RATE);
        p8_chorus[p8_cw]=pcm(out);
        float tap=RATE*(0.0045f+0.0022f*sinus(p8_chorus_phase)),tap2=RATE*(0.0045f-0.0022f*sinus(p8_chorus_phase));
        float l=read_ring(p8_chorus,1023,p8_cw,tap),r=read_ring(p8_chorus,1023,p8_cw,tap2);
        p8_cw=(p8_cw+1)&1023;
        *right=0.7f*out+0.6f*r;return 0.7f*out+0.6f*l;
    }
    *right=out;return out;
}
