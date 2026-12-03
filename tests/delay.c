#include "engine.c"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
// Exercise the actual return in isolation, using the same sample rate and controls.
int main(int argc,char **argv){
 if(argc!=7)return 2;
 int ms=atoi(argv[1]),knob=0;vco_defaults();vco_init();VAL(DOD,5)=100;
 while(knob<100&&vco_delay_ms()!=ms){VAL(DOD,0)=++knob;if(vco_delay_ms()>=ms)break;}
 VAL(DOD,1)=atoi(argv[2]);VAL(DOD,6)=atoi(argv[3]);VAL(DOD,7)=atoi(argv[4]);
 int mode=atoi(argv[5]);int n=atoi(argv[6])*RATE;BbdControls cfg=bbd_controls();
 for(int i=0;i<n;i++){
   float sig=0;
   if(mode==1&&i==0)sig=.6f;
   else if(mode==2&&i<RATE*.13f)sig=.22f*sinus(wrap(i*173.f/RATE));
   else if(mode==3&&i<RATE)sig=.25f*sinus(wrap(i*300.f/RATE))+.25f*sinus(wrap(i*3200.f/RATE));
   float sample=bbd_process(sig,&cfg);fwrite(&sample,4,1,stdout);
 }
 fprintf(stderr,"%.3f ms clock %.3f Hz\n",(float)vco_delay_ms(),cfg.rate*RATE);
}
