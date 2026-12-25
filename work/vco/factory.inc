// SPDX-License-Identifier: MPL-2.0
// Parameter indices share the layout in panels.h. A patch starts from the
// panel defaults within its own scope, then applies these overrides.
typedef struct { uint8_t knob,value; } FactoryValue;
typedef struct { int bank; const char *name; uint8_t count; const FactoryValue *values; } FactoryPatch;
#define PATCH(bank,name,...) {bank,name,sizeof((FactoryValue[]){__VA_ARGS__})/sizeof(FactoryValue),(const FactoryValue[]){__VA_ARGS__}}
static const FactoryPatch factory[]={
    PATCH(MS,"Twin Saw Lead",{0,1},{4,0},{6,53},{7,71},{8,17},{10,61},{11,38},{15,23},{23,12},{34,0},{35,0}),
    PATCH(MS,"Hollow Pulse",{0,2},{2,27},{4,1},{7,37},{8,41},{9,31},{10,51},{11,64},{14,54},{21,29},{34,0},{35,0}),
    PATCH(MS,"Bravissimo ESP",{0,1},{4,2},{6,51},{7,55},{10,53},{11,43},{13,31},{14,38},{21,50},{34,1},{35,1}),
    PATCH(SH,"Sub Bass",{0,22},{1,47},{2,95},{4,0},{8,33},{9,22},{10,48},{13,37},{14,32},{15,7}),
    PATCH(SH,"Pulse Steps",{0,18},{1,91},{2,27},{6,37},{7,1},{8,50},{9,50},{10,61},{13,22},{14,12},{22,1},{26,50}),
    PATCH(SH,"Saw Portamento",{0,95},{1,15},{2,13},{8,64},{9,26},{13,56},{14,72},{15,21},{21,35},{33,2}),
    PATCH(DR,"Kick and Snare",{3,79},{4,87},{5,21}),
    PATCH(DR,"Metal and Clap",{3,74},{4,63},{5,86}),
    PATCH(SR,"Dark Box",{3,80},{4,19}),
    PATCH(SR,"Bright Box",{3,76},{4,85}),
    PATCH(ORGAN,"Round Flutes",{0,8},{1,0},{2,8},{3,4},{4,0},{5,1},{10,2},{11,0},{16,15},{36,1},{37,83}),
    PATCH(ORGAN,"Percussive Keys",{0,4},{1,1},{2,8},{3,7},{4,3},{5,4},{10,3},{11,81},{17,9},{36,1},{37,79}),
    PATCH(ORGAN,"Harpsichord",{18,2},{16,0},{17,22},{36,1},{37,80}),
    PATCH(MAKER,"Slow Ensemble",{0,81},{1,52},{4,52},{5,74},{6,58},{7,95}),
    PATCH(MAKER,"Poly Brass",{0,0},{1,0},{2,92},{8,3},{9,61},{10,46}),
    PATCH(MAKER,"Reed Solo",{0,0},{1,0},{3,91},{12,4},{20,17},{21,23}),
    // 0.6: Korg Poly-800 (feet: 8 = 16', 4 = 8', 2 = 4', 1 = 2')
    PATCH(P800,"Brass 800",{0,0},{1,12},{2,31},{3,1},{4,0},{5,4},{6,24},{7,4},{10,1},{12,30},{13,3},{15,24},{16,7},{17,16},{18,24},{19,18},{20,22},{21,10},{24,6},{25,14},{26,14},{27,18},{28,10}),
    PATCH(P800,"Organ 800",{0,1},{1,15},{2,31},{3,0},{10,0},{12,72},{13,0},{15,0},{16,0},{17,0},{18,31},{19,0},{20,31},{21,4}),
    PATCH(P800,"Strings 800",{0,0},{1,6},{2,28},{3,1},{4,0},{5,6},{6,26},{7,5},{10,1},{12,48},{13,2},{15,6},{16,15},{17,20},{18,26},{19,20},{20,24},{21,18}),
    PATCH(DOD,"09 Quiet Return",{0,75},{1,39},{2,19},{3,22},{4,1},{5,50},{6,26},{7,15}),
    PATCH(DOD,"Reticon Runaway",{0,96},{1,90},{2,31},{3,36},{4,1},{5,80},{6,78},{7,45}),
    PATCH(MACHINES,"01 Spring Drums",{20,10},{21,76},{22,0},{23,0},{24,0},{28,0},{32,0},{40,0},{42,78},{43,1}),
    PATCH(MACHINES,"Beguine Piano",{20,4},{21,59},{22,56},{23,42},{24,0},{28,0},{32,0},{40,1},{41,77},{42,17},{43,1}),
    PATCH(MACHINES,"Lower to ESP",{20,10},{21,0},{22,0},{23,0},{24,1},{28,1},{32,1},{27,48},{31,84},{35,0},{38,0},{40,0},{43,1}),
    PATCH(MACHINES,"Fox Trot Trio",{20,10},{21,58},{22,52},{23,44},{24,1},{28,1},{32,1},{35,46},{31,70},{40,1},{41,55},{43,1},{44,3}),
    PATCH(MACHINES,"Bravissimo Solo",{20,1},{21,0},{22,0},{23,0},{24,1},{28,1},{32,1},{35,85},{31,90},{40,0},{43,1},{44,2}),
    PATCH(MACHINES,"Samba Brass",{20,2},{21,68},{22,54},{23,39},{24,0},{28,0},{32,0},{40,1},{41,65},{43,1},{44,3})
};
#undef PATCH
int factory_count(int bank){
    int count=0;
    for(unsigned i=0;i<sizeof(factory)/sizeof(factory[0]);i++)if(factory[i].bank==bank)count++;
    return count;
}
static const FactoryPatch *factory_find(int bank,int index){
    for(unsigned i=0;i<sizeof(factory)/sizeof(factory[0]);i++){
        if(factory[i].bank==bank&&index--==0)return &factory[i];
    }
    return 0;
}
const char *factory_name(int bank,int index){
    const FactoryPatch *p=factory_find(bank,index);
    return p?p->name:"";
}
// 0.7: the sends (pedals, DOD, spring, pan) are the mix, not the sound: presets leave them alone
static int is_send(int m,int k){
    static const uint8_t first[MACHINES]={68,40,20,8,52,28,16,48,255,255,255,255};
    return m<MACHINES&&first[m]!=255&&k>=first[m]&&k<first[m]+(m==ORGAN?8:4);
}
static int factory_owns(int bank,int k){
    if(is_send(bank==MACHINES?ORGAN:bank,k))return 0;
    switch(bank){
    case DR: return k>=3&&k<=5;
    case SR: return k==3||k==4;
    case SH: return k!=24&&k!=25&&k!=27; // keep local sequence routing and transpose
    case ORGAN: return k<20||k==36||k==37;
    case MACHINES: return (k>=20&&k<=35)||k==38||k==39||k>=40;
    default: return 1;
    }
}
int factory_scope(int bank,int k){return factory_owns(bank,k);}
int factory_apply(int bank,int index){
    const FactoryPatch *p=factory_find(bank,index);
    if(!p)return 0;
    int m=bank==MACHINES?ORGAN:bank;
    for(int k=0;k<4*pages[m];k++){
        if(factory_owns(bank,k))studio.val[m][k]=panels[m][k/4].knob[k%4].initial;
    }
    for(unsigned i=0;i<p->count;i++)studio.val[m][p->values[i].knob]=p->values[i].value;
    return 1;
}
