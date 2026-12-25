// SPDX-License-Identifier: MPL-2.0
// cc -O2 -DPLAT_HOST -DDDM_NO_PRIVATE -Iwork/base/include -Iwork/vco tests/superpartner09.c -lm -o /tmp/sp09 && /tmp/sp09
#include "engine.c"
#include <stdio.h>
#include <math.h>
#include <string.h>
static int errors,checked;
static int a,b,bpm,t;
#define REQUIRE(c) do{checked++; if(!(c)){if(errors++<10)printf("FAIL %s at A %d B %d BPM %d t %d line %d\n",#c,a,b,bpm,t,__LINE__);return;}}while(0)
static void setup(int style,int second,int tempo,int mode){
 a=style;b=second;bpm=tempo;t=0;
 vco_silence();vco_defaults();vco_init();
 VAL(ORGAN,20)=a;VAL(ORGAN,SP_RHYTHM2)=b;VAL(ORGAN,SP_START)=mode;
 VAL(ORGAN,SP_PERC)=1;VAL(ORGAN,SP_BASS)=1;VAL(ORGAN,40)=1;
 VAL(DR,7)=bpm-45;VAL(ORGAN,21)=VAL(ORGAN,22)=VAL(ORGAN,23)=85;
 VAL(MS,34)=VAL(MS,35)=0;VAL(DOD,2)=VAL(DOD,3)=VAL(SPRING,0)=0;
 vco_play(1);
}
static void on(int n){vco_note(ORGAN,n,100,1);}
static void off(int n){vco_release(ORGAN,n,1);}
static void advance(int samples){while(samples-->0)partner_clock(VAL(ORGAN,20));}
static int divisions(int s){return s==8||s==9||s==11||s==14?6:4;}
static int quarters(int s){return s>=14?3:4;}
// Independent timeline in sample units. No shared counter, tick or grid from DUT.
typedef struct {int style,count,next;unsigned drums,reg,low,chord,first;} Ref;
static void refstep(Ref *r){
 int s=r->style;
 r->drums=r->reg=r->low=r->chord=r->first=0;
 if(!s||r->next!=t)return;
 int d=divisions(s),den=bpm*d;
 int pos=r->count%(quarters(s)*d);
 unsigned bit=1u<<pos;r->first=pos==0;
 const PartnerStyle *p=partner_styles+s;
 unsigned masks[]={p->kick,p->snare,p->hat,p->open_hat,p->bongo,p->bell,p->clave};
 for(int i=0;i<7;i++)if(masks[i]&bit)r->drums|=1u<<i;
 r->reg=p->extra&bit?p->registration:0;
 r->low=!!(p->bass&bit);r->chord=!!(p->chord&bit);
 r->count++;
 r->next=(r->count*60*22050+den-1)/den;
}
static void pair(int x,int y,int tempo){
 setup(x,y,tempo,START_CONT);on(48);on(52);on(55);
 Ref A={.style=x},B={.style=y==x?0:y};
 int stop=(12*60*22050+tempo-1)/tempo;
 for(t=0;t<=stop;t++){
  unsigned old=partner_tick;partner_clock(x);
  if(old==partner_tick){
   if(t==A.next||(B.style&&t==B.next))REQUIRE(0);
   continue;
  }
  refstep(&A);refstep(&B);
  unsigned drums=0,men=0;
  for(int i=0;i<7;i++)if(pkit.amp[i])drums|=1u<<i;
  for(int i=0;i<5;i++)if(men_env[i])men|=1u<<i;
  unsigned expected=A.drums|B.drums;
  if(expected&(1u<<PK_CYL))expected&=~(1u<<PK_CYS);
  REQUIRE(drums==expected);
  REQUIRE(men==(A.reg|B.reg));
  REQUIRE((!!bass_env)==(A.low|B.low));REQUIRE((!!chord_env)==(A.chord|B.chord));
  REQUIRE((partner_lamp==1)==(A.first||B.first));
  // Clear only the observation taps to identify independent subsequent triggers.
  memset(pkit.amp,0,sizeof pkit.amp);memset(men_env,0,sizeof men_env);
  chord_env=bass_env=partner_lamp=0;
 }
 REQUIRE(A.count==12*divisions(a)+1);
 REQUIRE(!B.style||B.count==12*divisions(b)+1);
 REQUIRE(partner_bar==1+12/quarters(a));
}
static void modes(void){
 setup(10,9,120,START_HOLD);
 advance(RATE);REQUIRE(!partner_bar);
 on(48);advance(145);on(52);advance(289);on(55);advance(2000);
 off(52);advance(800);vco_note(ORGAN,55,0,1);advance(500);off(48);advance(RATE);
 REQUIRE(!lower_keys.n&&pk.n==3&&partner_root()==48&&partner_top()==55);
 on(50);on(53);on(57);off(53);off(57);off(50);advance(2);
 REQUIRE(pk.n==3&&partner_root()==50&&partner_top()==57);
 VAL(ORGAN,SP_START)=START_KEY;advance(2);
 REQUIRE(!pk.n&&partner_waiting);
 on(48);advance(1);REQUIRE(partner_lamp==1&&partner_pos==1);
 advance(22000);off(48);advance(50);
 REQUIRE(!pk.n&&partner_waiting&&!brav_idx&&!brav_duet);
 unsigned old=partner_tick;advance(12345);REQUIRE(partner_tick==old);
 on(53);advance(1);REQUIRE(partner_pos==1&&partner_pos2==1&&partner_lamp==1);
 off(53);vco_play(0);
 REQUIRE(!running&&!pk.n&&!partner_lamp&&!partner_bar&&!bass_env&&!partner_reg&&!chord_env);
 for(int i=0;i<7;i++)REQUIRE(!pkit.amp[i]);
 setup(14,15,45,START_KEYCONT);advance(1800);REQUIRE(!partner_bar);
 on(50);advance(5);off(50);advance(RATE*5);REQUIRE(partner_bar==2&&!pk.n);
 setup(10,0,120,START_CONT);on(48);on(60);advance(RATE+1);
 REQUIRE(fabsf(acc_inc*RATE-hz[48])<.01f);
 setup(8,10,300,START_CONT);VAL(ORGAN,SP_STYLE)=1;
 on(62);on(59);on(55);on(52);on(48);advance(4411);
 REQUIRE(chord_hold>0&&accordion_gap>0&&accordion_gap*4<chord_hold);
}
static void render_check(void){
 for(int s=1;s<=15;s++){
  setup(s,0,120,START_CONT);
  int32_t lr[256];double sum=0;
  for(int k=0;k<256;k++){
   vco_render(lr,128,4096);for(int i=0;i<256;i++){double f=lr[i]/8388608.;sum+=f*f;}
  }
  REQUIRE(sum>1e-4);
  vco_play(0);for(int k=0;k<16;k++)vco_render(lr,128,4096);
  REQUIRE(!partner_tick&&!partner_bar&&!pk.n);
 }
}
int main(void){
 int tempi[]={45,137,300};
 for(int k=0;k<3;k++){
  int before=errors;
  for(int i=1;i<=15;i++)for(int j=0;j<=15;j++)pair(i,j,tempi[k]);
  printf("%s %d BPM, 15 solo + 225 ordered pairs, 12 quarters + next downbeat, drums, bass, chords, Extra Men, lamp\n",before==errors?"PASS":"FAIL",tempi[k]);
 }
 int before=errors;modes();
 printf("%s HOLD stagger + same-block, zero velocity, KEY, KEY+CONT, STOP, octave, accordion\n",before==errors?"PASS":"FAIL");
 before=errors;render_check();printf("%s audio rendering and stopped clock for 15 solo rhythms\n",before==errors?"PASS":"FAIL");
 printf("%d assertions, %d failures\n",checked,errors);
 puts("Scope: native host only. Event times compared to an independent sample timeline using existing rhythm masks. No historical ROM, audio identity, USB, BLE, physical display or hardware CPU verification.");
 return !!errors;
}
