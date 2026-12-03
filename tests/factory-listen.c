// SPDX-License-Identifier: MPL-2.0
#include "engine.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

// Render one factory slot from silence; the two ESP patches need both ends
// of the documented lower-manual connection.
int main(int argc,char **argv){
    if(argc!=3)return 2;
    int bank=atoi(argv[1]),slot=atoi(argv[2]);
    vco_defaults();vco_init();
    VAL(DOD,2)=VAL(DOD,3)=VAL(SPRING,0)=0;
    assert(factory_apply(bank,slot)&&vco_valid());
    assert(!factory_apply(bank,factory_count(bank)));
    int linked=(bank==MS&&slot==2)||(bank==MACHINES&&slot==2);
    if(linked){factory_apply(MS,2);factory_apply(MACHINES,2);}
    if(bank==SH||bank==MACHINES||linked)vco_play(1);
    int part=linked||bank==MACHINES?ORGAN:bank==DOD?SH:bank;
    if(bank==DOD)factory_apply(SH,0);
    for(int block=0;block<900;block++){
        int chord=block/250,within=block%250;
        int notes[]={48+chord*2,51+chord*2,55+chord*2};
        int voices=part==ORGAN||part==MAKER||bank==SH&&slot==1?3:1;
        if(block<750){
            if(part==DR||part==SR){
                if(block%100==0)vco_hit(part-DR,(block/100)%4,.9f);
            }else if(within==0||within==180){
                for(int h=0;h<voices;h++){
                    if(within==0)vco_note(part,notes[h],102,linked||bank==MACHINES?1:2);
                    else vco_release(part,notes[h],linked||bank==MACHINES?1:2);
                }
            }
        }
        if(block==750)vco_play(0);
        int32_t audio[256];int16_t pcm16[256];
        vco_render(audio,128,4096);
        for(int i=0;i<256;i++)pcm16[i]=audio[i]/256;
        fwrite(pcm16,sizeof(*pcm16),256,stdout);
    }
}
