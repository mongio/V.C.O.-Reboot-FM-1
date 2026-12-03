// SPDX-License-Identifier: MPL-2.0
#include "engine.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

// Render one isolated SuperPartner registration per process for A/B comparisons.
// Args: style, rhythm, bass, chord, Extra Men, drum spring, held chord (0/1).
int main(int argc,char **argv){
    if(argc!=8)return 2;
    vco_defaults();vco_init();
    int style=atoi(argv[1]);
    assert(style>=0 && style<=15);
    VAL(ORGAN,20)=style;
    for(int i=0;i<3;i++) VAL(ORGAN,21+i)=atoi(argv[2+i]);
    VAL(ORGAN,40)=1;VAL(ORGAN,41)=atoi(argv[5]);VAL(ORGAN,42)=atoi(argv[6]);
    VAL(DOD,2)=VAL(DOD,3)=VAL(SPRING,0)=0;
    VAL(MS,34)=VAL(MS,35)=0;
    VAL(ORGAN,35)=VAL(ORGAN,37)=0;
    if(atoi(argv[7])){
        vco_note(ORGAN,48,100,1);vco_note(ORGAN,51,100,1);vco_note(ORGAN,55,100,1);
    }
    vco_play(1);
    for(int block=0;block<1150;block++){
        if(block==1000){vco_play(0);VAL(ORGAN,21)=0;}
        int32_t audio[256];int16_t pcm16[256];
        vco_render(audio,128,4096);
        for(int i=0;i<256;i++)pcm16[i]=audio[i]/256;
        fwrite(pcm16,sizeof(*pcm16),256,stdout);
    }
    return 0;
}
