// SPDX-License-Identifier: MPL-2.0
#include "engine.c"
#include <assert.h>
#include <stdio.h>
#include <math.h>
int main(void){
 vco_defaults();vco_init();vco_play(1);
 vco_note(ORGAN,48,100,1);vco_note(ORGAN,52,100,1);vco_note(ORGAN,55,100,1);
 VAL(ORGAN,SP_BASS)=0;VAL(ORGAN,40)=1;VAL(ORGAN,41)=80;
 VAL(ORGAN,SP_STYLE)=1;
 partner_keys();acc_inc=acc_phase=0;men_env[2]=1;partner_reg=TROMBONE;
 float peak=0;for(int i=0;i<1200;i++){float y=fabsf(extra_voice());if(y>peak)peak=y;}
 assert(peak>.005f&&brass_phase[0]!=brass_phase[2]);
 printf("PASS trombone with bass off (peak %.5f)\n",peak);
 for(int j=0;j<7;j++){
  partner_reset();partner_hit(j,1);float peak=0;
  for(int n=0;n<8000;n++){float y=fabsf(partner_drums(noise()));assert(isfinite(y));if(y>peak)peak=y;}
  assert(peak>.01f);printf("PASS percussion %d peak %.5f\n",j,peak);
 }
 for(int style=1;style<=15;style++)for(int n=1;n<8;n++)for(int duet=0;duet<8;duet++)for(int oct=0;oct<2;oct++){
  partner_reset();partner_keys();VAL(ORGAN,39)=1;VAL(ORGAN,38)=oct;
  for(int c=0;c<3;c++){VAL(ORGAN,24+4*c)=(n>>c)&1;VAL(ORGAN,25+4*c)=(duet>>c)&1;}
  unsigned hits=0;
  for(int j=0;j<96;j++){
   int pos=j%partner_styles[style].steps;
   if(brav_design[style].mask&(1u<<pos))hits++;
   brav_step(style,pos,2000);
   assert(brav_idx==((n&~duet)?hits:0));
   for(int k=0;k<4;k++)assert(isfinite(brav[k].inc[0]));
  }
  assert(hits&&((brav_duet!=0)==((n&duet)!=0)));
 }
 puts("PASS 1680 combinations of Phrases, rhythm, ON, DUET and octave range");
}
