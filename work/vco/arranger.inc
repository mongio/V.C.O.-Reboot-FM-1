// SPDX-License-Identifier: MPL-2.0
// Events are stored sparsely. A pattern can use the entire pool if desired.
unsigned ar_track,ar_cursor,ar_bar,ar_armed,ar_full;
volatile unsigned ar_changed;
static unsigned ar_pattern_now,ar_step_now,ar_song_now,ar_ticks;
static uint8_t ar_gates[AR_TRACKS][128];
static uint16_t ar_record_index[AR_TRACKS][128];
static unsigned ar_started_at[AR_TRACKS][128];
#define ARR (studio.arr)
int ar_current(void){return running?ar_pattern_now:ARR.pattern;}
int ar_position(void){return running?ar_step_now:ar_cursor;}
void ar_defaults(void){for(int i=0;i<AR_PATTERNS;i++)ARR.length[i]=16;ARR.bars=1;}
int ar_valid(void){
    if(ARR.count>AR_EVENTS||ARR.pattern>=AR_PATTERNS||!ARR.bars||ARR.bars>AR_BARS||ARR.song>1)return 0;
    for(int p=0;p<AR_PATTERNS;p++)if(!ARR.length[p]||ARR.length[p]>AR_STEPS)return 0;
    for(int b=0;b<AR_BARS;b++)if(ARR.chain[b]>=AR_PATTERNS)return 0;
    for(int i=0;i<ARR.count;i++){ArrNote *e=&ARR.notes[i];if(e->pattern>=AR_PATTERNS||e->track>=AR_TRACKS||e->step>=AR_STEPS||e->note>127||!e->velocity||e->velocity>127||!e->duration||e->duration>AR_STEPS)return 0;}
    return 1;
}
static void ar_voice(int track,int note,int vel){
    if(track==DR||track==SR){if(vel)vco_hit(track-DR,note,vel/127.f);return;}
    int m=track==6?ORGAN:track,manual=track==6?1:track==ORGAN?2:0;
    if(vel)vco_note(m,note,vel,manual);else vco_release(m,note,manual);
}
static void ar_end(int track,int note){
    unsigned idx=ar_record_index[track][note];
    if(!idx)return;
    ARR.notes[idx-1].duration=clamp(ar_ticks-ar_started_at[track][note],1,AR_STEPS);
    ar_record_index[track][note]=0;
}
void ar_close_recording(void){
    for(int t=0;t<AR_TRACKS;t++)for(int n=0;n<128;n++)ar_end(t,n);
}
void ar_input(int track,int note,int vel){
    if((unsigned)track>=AR_TRACKS||(unsigned)note>=128)return;
    if(!vel){ar_end(track,note);return;}
    if(!ar_armed||track!=(int)ar_track)return;
    int pattern=ar_current(),step=ar_position()%ARR.length[pattern],i;
    for(i=0;i<ARR.count;i++){ArrNote *e=&ARR.notes[i];if(e->track==track&&e->pattern==pattern&&e->step==step&&e->note==note)break;}
    if(i==ARR.count){if(i==AR_EVENTS){ar_full=1;return;}ARR.count++;}
    ARR.notes[i]=(ArrNote){pattern,track,step,note,vel,1};
    if(running&&track!=DR&&track!=SR){ar_record_index[track][note]=1+i;ar_started_at[track][note]=ar_ticks;}
    ar_changed=1;
}
void ar_erase(void){
    if(running)return;
    for(int i=0;i<ARR.count;){ArrNote *e=&ARR.notes[i];if(e->pattern==ARR.pattern&&e->track==ar_track&&e->step==ar_cursor)*e=ARR.notes[--ARR.count];else i++;}
    ar_full=0;ar_changed=1;
}
void ar_transport(int play){
    ar_close_recording();
    for(int t=0;t<AR_TRACKS;t++)for(int n=0;n<128;n++)if(ar_gates[t][n]){ar_voice(t,n,0);ar_gates[t][n]=0;}
    ar_ticks=ar_song_now=ar_step_now=0;ar_pattern_now=ARR.song?ARR.chain[0]:ARR.pattern;
    (void)play;
}
void ar_beat(void){
    if(ar_ticks){
        if(++ar_step_now>=ARR.length[ar_pattern_now]){ar_step_now=0;ar_song_now=(ar_song_now+1)%ARR.bars;ar_pattern_now=ARR.song?ARR.chain[ar_song_now]:ARR.pattern;}
    }
    ar_ticks++;
    for(int t=0;t<AR_TRACKS;t++)for(int n=0;n<128;n++)if(ar_gates[t][n]&&!--ar_gates[t][n])ar_voice(t,n,0);
    for(int i=0;i<ARR.count;i++){
        ArrNote *e=&ARR.notes[i];
        if(ar_record_index[e->track][e->note])continue;
        if(e->pattern!=ar_pattern_now||e->step!=ar_step_now||(ARR.mute&(1<<e->track)))continue;
        if(ar_gates[e->track][e->note])ar_voice(e->track,e->note,0);
        ar_voice(e->track,e->note,e->velocity);
        if(e->track!=DR&&e->track!=SR)ar_gates[e->track][e->note]=e->duration;
    }
}
