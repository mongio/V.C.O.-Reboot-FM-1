// SPDX-License-Identifier: MPL-2.0
#include "engine.h"
#include <stddef.h>
static int32_t audio[4096*2];
// 0.6 scene file: the studio, then the DDM patterns. A 0.5 file (the studio alone, 3692 bytes) still opens.
typedef struct {
    uint32_t magic;
    uint8_t val[10][64], kit[2][16][16], melody[STEPS], count;
    uint8_t song[2][128],song_count[2],dr_length[16];
    int8_t octave;
    uint8_t machine;
    Arrangement arr;
} Studio05;
static union { struct { Studio s; DdmBank d; } now; Studio05 old; } file;
static Studio candidate;
static struct { Studio s; DdmBank d; } out;
void init_editor(void) {
    vco_defaults();
    studio.val[MS][34]=studio.val[MS][35]=0;
    studio.val[ORGAN][36]=1;
    studio.val[ORGAN][37]=82;
    vco_init();
}
int32_t *render_audio(int n){vco_render(audio,n,4096);return audio;}
int read_value(int m,int p){return studio.val[m][p];}
void write_value(int m,int p,int v){
    if(m<0||m>=MACHINES||p<0||p>=4*pages[m]||v<0||v>panels[m][p/4].knob[p%4].max)return;
    studio.val[m][p]=v;
    if(m==DR&&(p==1||p==2))studio.val[DR][6]=studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]-1;
    if(m==DR&&p==6)studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]=v+1;
}
int scene_size(void){return sizeof out;}
int scene_old_size(void){return sizeof(Studio05);}
// 0.8: the DDM block's magic also dates the file: "VDD8" 0.8, "VDD7" 0.7, "VCOD" 0.6
void *scene_out(void){out.s=studio;out.d=ddm;out.d.magic=0x38444456u;return &out;}
void *scene_in(void){return &file;}
static int old_machine(int m){return m<DDM?m:m+2;}
int apply_scene_len(int len){
    if(len==(int)sizeof(Studio05)){
        Studio05 *o=&file.old;Studio keep=studio;
        vco_defaults();candidate=studio;studio=keep;
        for(int m=0;m<10;m++)for(int p=0;p<64&&p<4*pages[old_machine(m)];p++)candidate.val[old_machine(m)][p]=o->val[m][p];
        __builtin_memcpy(candidate.kit,o->kit,sizeof candidate.kit);__builtin_memcpy(candidate.melody,o->melody,sizeof candidate.melody);
        candidate.count=o->count;__builtin_memcpy(candidate.song,o->song,sizeof candidate.song);
        __builtin_memcpy(candidate.song_count,o->song_count,sizeof candidate.song_count);
        __builtin_memcpy(candidate.dr_length,o->dr_length,sizeof candidate.dr_length);
        candidate.octave=o->octave;candidate.machine=(uint8_t)old_machine(o->machine<10?o->machine:ORGAN);candidate.arr=o->arr;
        candidate.magic=o->magic;
    }else if(len==(int)sizeof out){
        candidate=file.now.s;
        if(file.now.d.magic==0x38444456u)ddm=file.now.d;
        else if(file.now.d.magic==0x37444456u){ddm=file.now.d;ddm.magic=0x38444456u;vco_from07(candidate.val);}   // 0.7
        else if(file.now.d.magic==0x44434f56u){   // a 0.6 scene: DDM in the 0.6 order, new controls at their start
            for(int k=0;k<2;k++)for(int p=0;p<32;p++)for(int i=0;i<16;i++)file.now.d.pattern[k][p][i]=ddm_remap06(file.now.d.pattern[k][p][i],k);
            file.now.d.magic=0x38444456u;ddm=file.now.d;vco_fill_new(candidate.val);vco_from07(candidate.val);
        }
    }else return 0;
    if(candidate.magic!=0x56434f32u)return 0;
    for(int k=0;k<2;k++)for(int p=0;p<16;p++)for(int s=0;s<16;s++)
        if(candidate.kit[k][p][s]>(k?15:127))return 0;
    if(candidate.arr.count>AR_EVENTS)return 0;
    for(unsigned i=0;i<candidate.arr.count;i++){ArrNote *e=&candidate.arr.notes[i];if((e->track==DR&&e->note>5)||(e->track==SR&&e->note>3))return 0;}
    Studio previous=studio;
    studio=candidate;int ok=vco_valid();studio=previous;
    if(ok){vco_silence();studio=candidate;vco_init();}
    return ok;
}
void set_machine(int m){studio.machine=m;}
int get_machine(void){return studio.machine;}
int kit_step(int k,int p,int s){return studio.kit[k][p][s];}
int ddm_step(int k,int p,int s){return ddm.pattern[k][p][s];}
void ddm_toggle(int k,int p,int s,int l){ddm.pattern[k][p][s]^=(uint16_t)(1u<<l);}
void ddm_pad(int v,int vel){ddm_hit(v,vel/127.f);}
int ddm_samples(void){return ddm_has_samples;}
void toggle_step(int k,int p,int s,int l){studio.kit[k][p][s]^=(1<<l);}
int kit_length(int k,int p){return k?(p>=12?12:16):studio.dr_length[p];}
int select_pattern(int p){if(p>=0&&p<8)studio.arr.pattern=p;return studio.arr.pattern;}
int pattern_length(int p,int n){if(n>=1&&n<=32)studio.arr.length[p]=n;return studio.arr.length[p];}
int get_notes(int p,int track,int step){
    int n=0;
    for(int i=0;i<studio.arr.count;i++){
        ArrNote *e=&studio.arr.notes[i];
        if(e->pattern==p&&e->track==track&&e->step==step)n++;
    } return n;
}
int record_input(int track,int step,int n,int v){
    ar_full=0;ar_armed=1;ar_track=track;ar_cursor=step;ar_input(track,n,v);
    return !ar_full;
}
void erase_step(int t,int s){ar_track=t;ar_cursor=s;ar_erase();}
void disarm(void){ar_close_recording();ar_armed=0;}
int song_mode(int v){if(v>=0)studio.arr.song=v;return studio.arr.song;}
int song_bars(int n){if(n>=1&&n<=32)studio.arr.bars=n;return studio.arr.bars;}
int song_entry(int i,int p){if(p>=0&&p<8)studio.arr.chain[i]=p;return studio.arr.chain[i];}
int local_size(void){return studio.count;}
int local_note(int i,int note){
    if(i<0||i>=STEPS)return 0;
    if(note>=0&&note<=129)studio.melody[i]=note;
    return studio.melody[i];
}
void local_length(int n){if(n>=0&&n<=STEPS)studio.count=n;}
int write_bar(int finish){
    int song=studio.val[DR][9],i=studio.val[DR][10];
    if(finish){studio.song_count[song]=i+1;return i+1;}
    studio.song[song][i]=studio.val[DR][11];
    if(studio.song_count[song]<=i)studio.song_count[song]=i+1;
    studio.val[DR][10]=i<127?i+1:127;return i+1;
}
int mute_track(int track,int flip){
    if(flip)studio.arr.mute^=1u<<track;
    return (studio.arr.mute>>track)&1;
}
