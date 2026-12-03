// SPDX-License-Identifier: MPL-2.0
#include "engine.h"
#include <stddef.h>
static int32_t audio[4096*2];
static Studio candidate;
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
int scene_size(void){return sizeof(Studio);}
Studio *scene_out(void){return &studio;}
Studio *scene_in(void){return &candidate;}
int apply_scene(void){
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
