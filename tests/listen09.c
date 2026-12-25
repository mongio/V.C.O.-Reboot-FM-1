// SPDX-License-Identifier: MPL-2.0
#include "engine.c"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
 if(argc!=2)return 1;
 int part=atoi(argv[1]);
 vco_defaults();vco_init();
 VAL(DR,7)=75;
 VAL(DOD,2)=VAL(DOD,3)=VAL(SPRING,0)=0;
 VAL(MS,34)=VAL(MS,35)=0;
 VAL(ORGAN,37)=0;VAL(ORGAN,43)=1;
 VAL(ORGAN,20)=part<3?10:part==3?4:part==4?2:10;
 VAL(ORGAN,SP_RHYTHM2)=part==5?9:0;
 VAL(ORGAN,21)=part==0||part>=4?72:0;
 VAL(ORGAN,22)=part>=3?61:0; VAL(ORGAN,23)=part>=3?50:0;
 VAL(ORGAN,SP_STYLE)=part==4?1:0;
 VAL(ORGAN,40)=part>=3;VAL(ORGAN,41)=part>=3?68:0;
 VAL(ORGAN,24)=VAL(ORGAN,32)=1;VAL(ORGAN,28)=part>=3;
 VAL(ORGAN,39)=part!=1;
 VAL(ORGAN,35)=part==1||part==2?72:part==5?42:0;
 VAL(ORGAN,SP_START)=3;vco_play(1);
 for(int i=0;i<4;i++){
  int root=(int[]){48,48,53,43}[i];
  vco_note(ORGAN,root,100,1);vco_note(ORGAN,root+4,100,1);vco_note(ORGAN,root+7,100,1);
  for(int j=0;j<100;j++){
   if(j==18||j==20||j==22)vco_release(ORGAN,root+(j==18?0:j==20?4:7),1);
   int32_t lr[882];vco_render(lr,440,4096);fwrite(lr,4,880,stdout);
   if(j%2){vco_render(lr,2,4096);fwrite(lr,4,4,stdout);}
  }
 }
 return 0;
}
