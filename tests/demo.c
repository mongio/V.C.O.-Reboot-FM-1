#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
static void sound(int n){
    int32_t stereo[256];int16_t out[256];
    while(n){int count=n<128?n:128;vco_render(stereo,count,4000);
        for(int i=0;i<2*count;i++)out[i]=stereo[i]/256;
        fwrite(out,4,count,stdout);n-=count;}
}
static void chord(int root,int vel){
    int intervals[]={0,3,7,10};
    for(int i=0;i<4;i++){int n=root+intervals[i];
        if(vel)vco_note(ORGAN,n,vel,2);else vco_release(ORGAN,n,2);}
}
int main(int argc,char **argv){
    if(argc!=4)return 2;
    vco_defaults();vco_init();studio.val[ORGAN][37]=86;
    studio.val[MS][34]=studio.val[MS][35]=0;studio.val[SPRING][0]=0;
    studio.val[DOD][5]=100;studio.val[DOD][0]=atoi(argv[1]);studio.val[DOD][1]=atoi(argv[2]);
    studio.val[DOD][2]=57;studio.val[DOD][3]=65;int n=atoi(argv[3])*44100;
    fprintf(stderr,"%d ms, feedback %d\n",vco_delay_ms(),studio.val[DOD][1]);
    chord(55,106);sound(6174);chord(55,0);sound(8820);
    chord(62,95);sound(4410);chord(62,0);sound(11026);
    vco_hit(0,1,.85f);sound(n-30430);
}
