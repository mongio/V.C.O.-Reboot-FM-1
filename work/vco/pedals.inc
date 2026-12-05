// SPDX-License-Identifier: MPL-2.0
// PT9 precedes the mono delay send; the CS9 stereo difference is retained
// on the main path, with its normal output feeding the mono effects.
static int16_t cs_line[1024] PLAT_POOL;
static unsigned cs_write;
static float cs_phase,pt_phase,cs_input,cs_return,pt_memory[8],pt_feedback,cs_tap,pt_coeff;
static float cs_ramp,pt_ramp;
// 0.7: the two pedals as separate stages, so each can stand before (PRE) or after (POST) the delay and spring
static void pedals_tick(unsigned tick){
    cs_ramp+=(VAL(CS9,2)-cs_ramp)*0.012f;
    pt_ramp+=(VAL(PT9,3)-pt_ramp)*0.012f;
    if(!(tick&7)){
        float cs_hz=VAL(CS9,FX_SYNC)?tempo_hz(VAL(CS9,FX_SYNC)):0.12f+4.4f*UNIT(CS9,0)*UNIT(CS9,0);
        float pt_hz=VAL(PT9,FX_SYNC)?tempo_hz(VAL(PT9,FX_SYNC)):0.06f+5.9f*UNIT(PT9,0)*UNIT(PT9,0);
        cs_phase=wrap(cs_phase+8*cs_hz/RATE);
        pt_phase=wrap(pt_phase+8*pt_hz/RATE);
        cs_tap=RATE*(0.0058f+0.0025f*UNIT(CS9,1)*sinus(cs_phase));
        float cutoff=520*fm_exp2f(2.95f*UNIT(PT9,1)*sinus(pt_phase));
        float g=fm_tanf(FM_PI*cutoff/RATE);pt_coeff=(1-g)/(1+g);
    }
}
static float pt9_process(float in){
    if(pt_ramp<0.0001f&&!VAL(PT9,3))return in;
    float shifted=sat(in+pt_feedback*0.82f*UNIT(PT9,2));
    for(int j=0;j<8;j++){
        float y=pt_memory[j]-pt_coeff*shifted;
        pt_memory[j]=shifted+pt_coeff*y;shifted=y;
    }
    pt_feedback=shifted;
    return in+(0.5f*(in+shifted)-in)*pt_ramp;
}
static void cs9_process(float mono,float *left,float *right){
    cs_input+=0.68f*(mono-cs_input);cs_line[cs_write]=pcm(cs_input);
    float wet=read_ring(cs_line,1023,cs_write,cs_tap);
    cs_return+=0.61f*(wet-cs_return);cs_write=(cs_write+1)&1023;
    *left=mono+cs_ramp*(0.48f*cs_return-0.18f*mono);
    *right=mono+cs_ramp*(-0.48f*cs_return-0.18f*mono);
}
