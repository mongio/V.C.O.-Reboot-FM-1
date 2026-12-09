// SPDX-License-Identifier: MPL-2.0
// 0.8 SuperPartner checks: ADD PERCUSSION, START modes, Bravissimo notes and DUET, Wha Wha Guitar, 0.7 conversion.
// cc -O2 -DPLAT_HOST -DDDM_NO_PRIVATE -Iwork/base/include -Iwork/vco tests/superpartner08.c -lm -o /tmp/sp08
#define _POSIX_C_SOURCE 199309L
#include <time.h>
#include "engine.c"
#include <stdio.h>
#include <math.h>
#include <string.h>
static double rms_run(int blocks,double *peak){double s=0;*peak=0;int32_t a[256];
  for(int b=0;b<blocks;b++){vco_render(a,128,4096);for(int i=0;i<256;i++){double x=a[i]/8388608.0;s+=x*x;if(fabs(x)>*peak)*peak=fabs(x);}}
  return sqrt(s/(blocks*256));}
static void setup(int style){vco_silence();vco_defaults();vco_init();VAL(ORGAN,20)=style;VAL(ORGAN,21)=80;VAL(ORGAN,22)=0;VAL(ORGAN,23)=0;
  VAL(DOD,2)=VAL(DOD,3)=VAL(SPRING,0)=0;VAL(MS,34)=VAL(MS,35)=0;VAL(ORGAN,35)=0;VAL(ORGAN,37)=0;VAL(ORGAN,40)=0;}
int main(){
  double pk_;
  // 1 ADD PERCUSSION
  for(int st=1;st<=15;st++){setup(st);vco_play(1);double on=rms_run(400,&pk_);
    setup(st);VAL(ORGAN,SP_PERC)=0;vco_play(1);double off=rms_run(400,&pk_);
    printf("style %2d perc on rms %.4f off %.6f\n",st,on,off);}
  // 2 START modes, rhythm only, keys pressed during blocks 100-200
  const char *nm[]={"Cont","Key+Cont","Key","Hold"};
  for(int m=0;m<4;m++){setup(1);VAL(ORGAN,SP_START)=m;VAL(ORGAN,22)=80;VAL(ORGAN,23)=80;vco_play(1);
    double a=rms_run(100,&pk_);vco_note(ORGAN,48,100,1);vco_note(ORGAN,52,100,1);vco_note(ORGAN,55,100,1);
    double b=rms_run(100,&pk_);vco_release(ORGAN,48,1);vco_release(ORGAN,52,1);vco_release(ORGAN,55,1);
    double c=rms_run(150,&pk_);double d=rms_run(100,&pk_);
    printf("start %-8s before %.4f held %.4f after %.4f later %.4f pk.n=%d\n",nm[m],a,b,c,d,pk.n);}
  // 3 Bravissimo notes
  setup(1);VAL(ORGAN,21)=0;VAL(ORGAN,31)=84;vco_play(1);
  vco_note(ORGAN,48,100,1);vco_note(ORGAN,52,100,1);vco_note(ORGAN,55,100,1);
  int32_t a[256];float last[3]={0};int count=0;printf("arp: ");
  for(int b=0;b<400&&count<40;b++){vco_render(a,128,4096);for(int l=0;l<3;l++)if(brav[l].inc[0]!=last[l]||brav[l].amp==1){ if(brav[l].amp>0.99f&&brav[l].inc[0]!=0){int note=(int)lround(69+12*log2(brav[l].inc[0]*RATE/440));printf("%d:%d ",l,note);count++;}last[l]=brav[l].inc[0];}}
  printf("\n");
  // duet on column I and III, arp on II
  setup(1);VAL(ORGAN,21)=0;VAL(ORGAN,25)=1;VAL(ORGAN,33)=1;vco_play(1);
  vco_note(ORGAN,48,100,1);vco_note(ORGAN,52,100,1);vco_note(ORGAN,55,100,1);count=0;memset(last,0,sizeof last);printf("duet: ");
  unsigned prevslot=0,prevd=0;
  for(int b=0;b<600&&count<30;b++){vco_render(a,128,4096);if(brav_duet!=prevd){prevd=brav_duet;int note=(int)lround(69+12*log2(brav[2].inc[0]*RATE/440));printf("D%d ",note);count++;}
    if(brav_slot!=prevslot){prevslot=brav_slot;int l=(brav_slot-1)&1;int note=(int)lround(69+12*log2(brav[l].inc[0]*RATE/440));printf("A%d ",note);count++;}}
  printf("\n");
  // 5 Wah Extra Men bossa
  setup(1);VAL(ORGAN,21)=0;VAL(ORGAN,24)=VAL(ORGAN,28)=VAL(ORGAN,32)=0;VAL(ORGAN,40)=1;VAL(ORGAN,41)=80;vco_play(1);
  vco_note(ORGAN,48,100,1);vco_note(ORGAN,52,100,1);vco_note(ORGAN,55,100,1);
  printf("wah rms %.4f\n",rms_run(400,&pk_));
  // 6 conversion
  uint8_t o[MAXP]={0};o[SP_PERC]=1;o[SP_STYLE]=0;vco_organ07(o);printf("conv perc1 -> perc %d style %d\n",o[SP_PERC],o[SP_STYLE]);
  memset(o,0,sizeof o);o[SP_STYLE]=1;vco_organ07(o);printf("conv perc0 acc -> perc %d style %d\n",o[SP_PERC],o[SP_STYLE]);
  // 7 timing
  setup(8);VAL(ORGAN,22)=80;VAL(ORGAN,23)=80;VAL(ORGAN,40)=1;VAL(ORGAN,41)=80;vco_play(1);
  vco_note(ORGAN,48,100,1);vco_note(ORGAN,52,100,1);vco_note(ORGAN,55,100,1);
  struct timespec t0,t1;clock_gettime(CLOCK_MONOTONIC,&t0);for(int b=0;b<2000;b++)vco_render(a,128,4096);clock_gettime(CLOCK_MONOTONIC,&t1);
  printf("time %.3f s for %.1f s audio\n",(t1.tv_sec-t0.tv_sec)+(t1.tv_nsec-t0.tv_nsec)/1e9,2000*128/22050.0);
  return 0;}
