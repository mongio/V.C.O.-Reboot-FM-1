// SPDX-License-Identifier: MPL-2.0
// 0.6: the delay return alone (stereo, with its hiss) for a spectral comparison with the duo's recordings.
#include "engine.c"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
 int ms=argc>1?atoi(argv[1]):451,secs=argc>2?atoi(argv[2]):8,knob=0;
 vco_defaults();vco_init();VAL(DOD,5)=100;VAL(DOD,4)=1;
 while(knob<100&&vco_delay_ms()<ms)VAL(DOD,0)=++knob;
 VAL(DOD,1)=55;
 BbdControls cfg=bbd_controls();
 for(int i=0;i<secs*RATE;i++){
   float t=(float)(i%(RATE/2))/RATE,sig=(i/(RATE/2))%2==0&&t<0.12f?0.25f*sinus(wrap(i*110.f/RATE))*(1-t/0.12f):0;
   if((i&63)==0)cfg=bbd_controls();
   float r=bbd_process(sig,&cfg);
   float lr[2]={r+0.65f*hiss_out[0],r+0.65f*hiss_out[1]};fwrite(lr,4,2,stdout);
 }
 fprintf(stderr,"%d ms corner %.0f Hz\n",vco_delay_ms(),hiss_corner);
}
