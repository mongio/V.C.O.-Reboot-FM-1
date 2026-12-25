// SPDX-License-Identifier: MPL-2.0
#include "engine.h"
static uint32_t last_keys,last_buttons,next_refresh;
static uint8_t page_no, pattern_edit, lane, cursor, sr_edit_b, key_part[NKEYS], key_note[NKEYS], key_manual[NKEYS];
static uint8_t last_pressure[NKEYS];
static uint8_t keyboard_part, melody_edit, dirty, ddm_dirty, redraw=1;
static const uint8_t partner_pages[]={5,11,12,6,7,8,10,14,9};
enum { PARTNER_PAGES=sizeof(partner_pages) };
static int factory_cursor=-1;
static uint8_t partner_view,partner_page;
static uint8_t live_page=1,focus_knob;
static const uint8_t performance_controls[8][4]={
    {8,10,11,39},{8,9,10,23},{0,7,5,3},{0,1,4,3},{36,37,16,19},{0,1,7,23},{1,5,2,6},{12,13,15,11}
};
static int panel_index(int m,int k){return live_page&&m<DOD?performance_controls[m][k]:page_no*4+k;}
static char status_text[36];
static uint32_t status_until;
static unsigned arrange_view,arrange_song;
static int set_value(int a,int x,int hi){return clamp(a+x,0,hi);}
static void number(int x,char *buf){
    char rev[12];int n=0;
    if(x<0){*buf++='-';x=-x;}
    do{rev[n++]=(char)('0'+x%10);x/=10;}while(x);
    while(n)*buf++=rev[--n];
    *buf=0;
}
static void label_copy(char *s,const char *a,int limit){
    int i=0;while(i+1<limit&&a&&a[i]){s[i]=a[i];i++;}s[i]=0;
}
void app_say(const char *a,const char *b){
    label_copy(status_text,a,sizeof status_text);
    int i=0;while(status_text[i])i++;
    if(b&&*b&&i<32){status_text[i++]=' ';label_copy(status_text+i,b,sizeof status_text-i);}
    status_until=plat_ms()+1200;redraw=1;
}
// Only the audio callback owns live voices. Panel events cross on a single-producer ring.
typedef struct {uint8_t kind,m,n,v;} PanelEvent;
static PanelEvent events[128];
static volatile unsigned wr,rd,overflow;
static void post(int kind,int m,int n,int v){
    unsigned next=(wr+1)&127;
    if(next==rd){overflow=1;return;}
    events[wr]=(PanelEvent){kind,m,n,v};
    __asm__ volatile("" ::: "memory");
    wr=next;
}
static int midi_lane(int m,int n){
    switch(n){case 35:case 36:return 0;case 38:case 40:return 1;case 42:case 44:return 2;case 46:return 3;
    case 49:case 51:return m==DR?4:3;case 39:return m==DR?5:-1;default:return -1;}
}
static int ddm_midi(int n){
    static const uint8_t gm[18]={36,38,37,48,45,42,46,49,39,63,64,65,76,56,67,68,69,54};
    for(int i=0;i<18;i++)if(gm[i]==n)return i;
    return n==35?0:n==40?1:n==44?6:n==51?8:-1;
}
static void midi_events(void){
    uint32_t packet;int port;
    while(plat_midi_in(&packet,&port)){
        int st=(packet>>8)&255,cmd=st>>4,ch=st&15,n=(packet>>16)&127,v=(packet>>24)&127;
        // 0.6: channel 6 the Poly-800, channel 12 the DDM-110/220 (General MIDI drum notes)
        int m=ch==0?MS:ch==1?SH:ch==2?ORGAN:ch==3?MAKER:ch==4?ORGAN:ch==5?P800:ch==9?DR:ch==10?SR:ch==11?DDM:-1;
        if(m<0)continue;
        if(cmd==14)vco_bend(m,n+(v<<7));
        if(cmd==11&&n==1)vco_wheel(m,v);
        if(m==MAKER&&(cmd==10||cmd==13))vco_pressure(cmd==13?-1:n,cmd==13?n:v);
        if(cmd==11&&(n==120||n==123)){vco_silence();continue;}
        if(cmd==9&&v){
            if(m==DR||m==SR){int l=midi_lane(m,n);if(l>=0){ar_input(m,l,v);vco_hit(m-DR,l,v/127.0f);}}
            else if(m==DDM){int l=ddm_midi(n);if(l>=0)ddm_hit(l,v/127.0f);}
            else {ar_input(ch==4?6:m,n,v);vco_note(m,n,v,ch==4?1:ch==2?2:0);}
        }else if((cmd==8||cmd==9)&&m!=DDM){ar_input(ch==4?6:m,n,0);vco_release(m,n,ch==4?1:ch==2?2:0);}
    }
}
void app_render(int32_t *lr,uint32_t n,uint32_t master){
    if(overflow){rd=wr;overflow=0;vco_silence();}
    while(rd!=wr){PanelEvent e=events[rd];rd=(rd+1)&127;
        if(e.kind<=2||(e.kind>=4&&e.kind<=7)){
            int tr=e.kind==2?e.m+DR:((e.kind==4||e.kind==5)?6:e.m);
            ar_input(tr,e.n,(e.kind==1||e.kind==5||e.kind==7)?0:e.v);
        }
        if(e.kind==0||e.kind==4||e.kind==6)vco_note(e.m,e.n,e.v,e.kind==4?1:e.kind==6?2:0);
        if(e.kind==1||e.kind==5||e.kind==7)vco_release(e.m,e.n,e.kind==5?1:e.kind==7?2:0);
        if(e.kind==2)vco_hit(e.m,e.n,e.v?e.v/127.0f:0.88f);
        if(e.kind==3)vco_play(e.v);
        if(e.kind==8)vco_pressure(e.n,e.v);
        if(e.kind==9)ddm_hit(e.n,e.v?e.v/127.0f:0.85f);
    }
    midi_events();vco_render(lr,n,master);
}
void app_panic(void){rd=wr;vco_silence();}
static void load_all(void);
void app_init(void){
    // 0.6: the studio in parts; a 0.5 or 0.3 studio is converted once (store.inc)
    load_all();
    keyboard_part=studio.machine<DOD?studio.machine:MS;live_page=studio.machine<DOD;vco_init();
}
static void select_part(int m){
    factory_cursor=-1;partner_view=0;
    studio.machine=clamp(m,0,MACHINES-1);
    if(studio.machine<DOD)keyboard_part=studio.machine;
    live_page=studio.machine<DOD;focus_knob=0;
    page_no=pattern_edit=melody_edit=lane=cursor=0;redraw=1;
}
static int pattern_id(void){
    if(studio.machine==DR)return studio.val[DR][1]*8+studio.val[DR][2];
    if(studio.machine==DDM)return studio.val[DDM][4*sr_edit_b+1];
    return studio.val[SR][1]*2+sr_edit_b;
}
static int grid_length(void){return studio.machine==DR?studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]:studio.machine==DDM?studio.val[DDM][12]+1:studio.val[SR][1]>=6?12:16;}
static int lane_count(void){return studio.machine==DR?7:studio.machine==DDM?10:4;}
// DDM lanes as on the machines: ACCENT first, then the nine pads
static int ddm_bit(void){return lane==0?9:lane-1;}
static const char *lane_label(void){return studio.machine==DDM?ddm_voice_name[lane==0?18:9*sr_edit_b+lane-1]:lane_name[studio.machine-DR][lane];}
static int step_on(int step){
    if(studio.machine==DDM)return ddm.pattern[sr_edit_b][pattern_id()][step]&(1u<<ddm_bit());
    return studio.kit[studio.machine-DR][pattern_id()][step]&(1<<lane);
}
static void set_step(int step,int mode){
    int bit=1<<lane;
    if(studio.machine==DDM){
        uint16_t *mask=&ddm.pattern[sr_edit_b][pattern_id()][step];bit=1<<ddm_bit();
        if(mode==2)*mask^=bit;else if(mode)*mask|=bit;else *mask&=~bit;
        if((*mask&bit)&&lane>0&&!vco_running())post(9,DDM,9*sr_edit_b+lane-1,0);
        ddm_dirty=dirty=redraw=1;return;
    }
    uint8_t *mask=&studio.kit[studio.machine-DR][pattern_id()][step];
    if(mode==2)*mask^=bit;else if(mode)*mask|=bit;else *mask&=~bit;
    if((*mask&bit)&&lane<6&&!vco_running())post(2,studio.machine-DR,lane,0);
    dirty=redraw=1;
}
static void seq_push(int val){
    if(studio.count==STEPS){app_say("100 steps full","");return;}
    studio.melody[studio.count++]=val;dirty=redraw=1;
}
#include "arranger_ui.inc"
#include "store.inc"
#include "pages06.inc"
static void input_poll(void){
    static const uint8_t white[16]=PLAT_WHITE_KEYS;
    touch_poll();
    uint32_t buttons=plat_buttons(),down=buttons&~last_buttons,keys=touch_keys();
    last_buttons=buttons;
    int m=studio.machine;
    // SAVE: a short press stores the studio, held (0.7 s) opens the save page (named preset or scene)
    if(down&(1u<<B_SAVE)){save_down_at=plat_ms()|1;down&=~(1u<<B_SAVE);if(save_view){int z[4]={0};save_input(1u<<B_SAVE,0,0,z);save_down_at=0;}}
    if(save_down_at&&(buttons&(1u<<B_SAVE))&&plat_ms()-save_down_at>700){save_down_at=0;save_open();}
    if(save_down_at&&!(buttons&(1u<<B_SAVE))){
        save_down_at=0;
        if(ar_armed&&vco_running())app_say("Stop recording to save","");
        else{int ok=save_all();if(ok)dirty=0;app_say(ok?"Studio saved":"Save failed","");}
    }
    if(save_view){int delta[4];for(int i=0;i<4;i++)delta[i]=plat_enc(EN_K1+i);
        int s=plat_enc(EN_SELECT),p=plat_enc(EN_PRESET);plat_enc(EN_ALGO);
        if(s||p||delta[0]||delta[1]||delta[2]||delta[3]||down)save_input(down,s,p,delta);
        last_keys=keys;return;}
    // GLO: SYSTEM, then the cassette master's two pages, then back
    if(down&(1u<<B_GLO)){
        if(!system_view&&!(m==DR&&page_no>=3&&!live_page)){system_view=1;down&=~(1u<<B_GLO);redraw=1;}
        else if(system_view){system_view=0;}
    }
    if(system_view){int delta[4];for(int i=0;i<4;i++)delta[i]=plat_enc(EN_K1+i);
        int p=plat_enc(EN_PRESET);plat_enc(EN_SELECT);plat_enc(EN_ALGO);
        if(down&(1u<<B_HOME)){system_view=0;}
        else{if(p||delta[0]||down)system_input(down,p,delta);
            if(down&(1u<<B_PLAY)){post(3,0,0,!vco_running());next_refresh=plat_ms()+35;}
            goto keys_input;}
    }
    // ALGO: the instruments in playing order, the Bravissimo after the organ, the multitrack last (effects: FX)
    int d=plat_enc(EN_ALGO);
    if(d){
        static const int8_t order[]={MS,SH,P800,ORGAN,-2,MAKER,DR,SR,DDM,-3};
        int n=sizeof order,pos=0;
        for(int i=0;i<n;i++)if(arrange_view?order[i]==-3:partner_view?order[i]==-2:order[i]==m)pos=i;
        int next=set_value(pos,d,n-1);
        if(order[next]==-3){arrange_view=1;arrange_song=0;}
        else{if(arrange_view){ar_armed=0;ar_close_recording();}arrange_view=0;
            if(order[next]==-2){select_part(ORGAN);partner_view=1;partner_page=0;live_page=0;page_no=partner_pages[0];}
            else select_part(order[next]);
            m=studio.machine;preset_name[0]=0;}
    }
    if((down&(1u<<B_SEQ))&&((buttons&(1u<<B_HOME))||(!arrange_view&&m!=DR&&m!=SR&&m!=SH&&m!=DDM))){
        arrange_view=1;arrange_song=0;down&=~((1u<<B_SEQ)|(1u<<B_HOME));redraw=1;
    }else if(arrange_view&&(down&(1u<<B_HOME))){
        arrange_view=ar_armed=0;ar_close_recording();select_part(studio.machine);
    }
    if(arrange_view){
        int delta[4];for(int i=0;i<4;i++)delta[i]=plat_enc(EN_K1+i);
        ar_panel(down,plat_enc(EN_SELECT),plat_enc(EN_PRESET),delta);
        if(down&(1u<<B_PLAY)){post(3,0,0,!vco_running());next_refresh=plat_ms()+35;}
        if(down&(1u<<B_OCTDN))studio.octave=clamp(studio.octave-1,-3,3);
        if(down&(1u<<B_OCTUP))studio.octave=clamp(studio.octave+1,-3,3);
        goto keys_input;
    }
    if(down&(1u<<B_HOME)){select_part(studio.machine>=DOD?keyboard_part:studio.machine);m=studio.machine;app_say("V.C.O. REBOOT","0.9 LAB");}
    if(down&(1u<<B_FX)){select_part(m>=DOD&&m<PT9?m+1:DOD);m=studio.machine;}
    if(down&(1u<<B_GLO)){
        if(m==DR&&page_no==4&&!live_page)select_part(keyboard_part);   // the last cassette page: back
        else{int next=m==DR&&page_no==3?4:3;
            uint8_t playable=keyboard_part;select_part(DR);keyboard_part=playable;m=DR;page_no=next;live_page=0;}
    }
    if(down&(1u<<B_ENV)){if(m==MS||m==SH||m==MAKER||m==P800||m==ORGAN){live_page=0;page_no=m==MAKER?4:m==P800?(page_no==4?6:4):m==ORGAN?4:3;pattern_edit=melody_edit=0;}}
    if(down&(1u<<B_LFO)){if(m==MS||m==SH||m==P800){live_page=0;page_no=m==P800?8:4;pattern_edit=melody_edit=0;}}
    if(down&(1u<<B_ARP)){if(m==ORGAN){factory_cursor=-1;if(partner_view)select_part(ORGAN);else{partner_view=1;partner_page=0;live_page=0;page_no=partner_pages[0];}redraw=1;}if(m==SH){studio.val[SH][22]=(studio.val[SH][22]+1)%4;live_page=0;page_no=5;dirty=1;}}
    if(down&(1u<<B_SEQ)){
        live_page=0;
        if(m==DR||m==SR||m==DDM){pattern_edit=!pattern_edit;lane=cursor=0;}
        else if(m==SH){melody_edit=!melody_edit;page_no=6;}
        else app_say("SEQ on DR, SR, DDM or SH","");
    }
    if(partner_view&&(down&(1u<<B_EDIT))){partner_page=(partner_page+1)%PARTNER_PAGES;page_no=partner_pages[partner_page];focus_knob=0;}
    else if(down&(1u<<B_EDIT)){pattern_edit=melody_edit=0;page_no=live_page?0:(page_no+1)%pages[m];live_page=0;focus_knob=0;}
    if(down&(1u<<B_SEL)){
        if(!pattern_edit&&!melody_edit&&(m==ORGAN||m==MS)){
            int linked=!studio.val[MS][35];studio.val[MS][35]=studio.val[MS][34]=linked;
            studio.val[ORGAN][37]=linked?0:82;studio.val[ORGAN][35]=linked?0:80;   // 0.8: the arp heard without the ESP
            app_say(linked?"Bravissimo > ESP":"Manual play","");dirty=1;
        }else if(!pattern_edit&&m==DR&&page_no==2){
            studio.song_count[studio.val[DR][9]]=studio.val[DR][10]+1;dirty=1;app_say("Song end set","");
        }
        else if(melody_edit)seq_push(129);
        else if(pattern_edit){set_step(cursor,0);cursor=(cursor+1)%grid_length();}
    }
    if(down&(1u<<B_REC)){
        if(!pattern_edit&&m==DR&&page_no==2){
            int song=studio.val[DR][9],i=studio.val[DR][10];
            studio.song[song][i]=studio.val[DR][11];
            if(studio.song_count[song]<=i)studio.song_count[song]=i+1;
            studio.val[DR][10]=clamp(i+1,0,127);dirty=1;app_say("Measure written","");
        }else if(pattern_edit){set_step(cursor,1);cursor=(cursor+1)%grid_length();}
        else if(melody_edit)seq_push(128);
    }
    if(down&(1u<<B_PLAY)){post(3,0,0,!vco_running());next_refresh=plat_ms()+35;}
    if(down&(1u<<B_OCTDN)){if(melody_edit&&buttons&(1u<<B_REC)){studio.count=0;app_say("Sequence cleared","");}else studio.octave=clamp(studio.octave-1,-3,3);dirty=1;}
    if(down&(1u<<B_OCTUP)){studio.octave=clamp(studio.octave+1,-3,3);dirty=1;}
    d=plat_enc(EN_SELECT);
    int preset=plat_enc(EN_PRESET);
    if(d||preset)redraw=1;
    // PRESET: the factory presets, then the user's named ones (SAVE held stores them)
    int bank=partner_view?MACHINES:m;
    int fcount=factory_count(bank),bank_size=fcount+(bank<USER_BANKS?user_count(bank):0);
    if(preset&&!pattern_edit&&!melody_edit&&bank_size){
        int next=(factory_cursor<0&&preset<0?0:factory_cursor)+preset;
        factory_cursor=((next%bank_size)+bank_size)%bank_size;
        if(factory_cursor<fcount){factory_apply(bank,factory_cursor);
            int i=0;const char *f=factory_name(bank,factory_cursor);while(f[i]&&i<NAME_LEN){preset_name[i]=f[i];i++;}preset_name[i]=0;
            app_say("Preset",factory_name(bank,factory_cursor));}
        else{int slot=user_slot(bank,factory_cursor-fcount);user_apply(bank,slot);
            name_trim(preset_name,user_bank[bank].name[slot]);app_say("User",preset_name);}
        dirty=1;preset=0;
    }
    if(pattern_edit){
        lane=set_value(lane,d,lane_count()-1);
        if(preset){int p=m==DR?2:m==DDM?4*sr_edit_b+1:1;studio.val[m][p]=set_value(studio.val[m][p],preset,m==DDM?31:7);cursor=0;dirty=1;}
    }else if(partner_view&&(d||preset)){partner_page=set_value(partner_page,d+preset,PARTNER_PAGES-1);page_no=partner_pages[partner_page];focus_knob=0;
    }else if(d||preset){
        int next=clamp((live_page?-1:page_no)+d+preset,m<DOD?-1:0,pages[m]-1);
        live_page=next<0;page_no=live_page?0:next;focus_knob=0;
    }
    if(m==DR)studio.val[DR][6]=studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]-1;
    for(int k=0;k<4;k++){
        int change=plat_enc(EN_K1+k);
        if(!change)continue;
        if(pattern_edit){
            if(k==0)lane=set_value(lane,change,lane_count()-1);
            if(k==1)cursor=set_value(cursor,change,grid_length()-1);
            if(k==2){int p=m==DR?2:m==DDM?4*sr_edit_b+1:1;studio.val[m][p]=set_value(studio.val[m][p],change,m==DDM?31:7);cursor=0;}
            if(k==3){if(m==SR||m==DDM)sr_edit_b=change>0;else studio.val[DR][1]=change>0;}
        }else{
            if(partner_view&&page_no==12&&k==3){
                studio.val[DR][7]=set_value(studio.val[DR][7],change,255);
                focus_knob=k;dirty=redraw=1;continue;
            }
            int idx=panel_index(m,k);const Knob *control=&panels[m][idx/4].knob[idx%4];
            if(!control->label)continue;focus_knob=k;studio.val[m][idx]=set_value(studio.val[m][idx],change,control->max);
        }
        if(m==DR&&!pattern_edit&&panel_index(m,k)==6)
            studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]=studio.val[DR][6]+1;
        dirty=redraw=1;
    }
keys_input:
    for(int k=0;k<NKEYS;k++){
        int on=(keys>>k)&1,was=(last_keys>>k)&1;
        if(on&&!was){
            int note=53+k+studio.octave*12;key_part[k]=255;key_manual[k]=0;last_pressure[k]=0;
            if(!arrange_view&&pattern_edit){for(int j=0;j<grid_length();j++)if(white[j]==k){set_step(j,2);cursor=j;break;}}
            else if(!arrange_view&&melody_edit){seq_push(note);post(0,SH,note,104);key_part[k]=SH;key_note[k]=note;}
            else if(keyboard_part==DR||keyboard_part==SR){int l=k%(keyboard_part==DR?6:4);post(2,keyboard_part-DR,l,touch_vel(k));}
            else if(keyboard_part==DDM){int v=studio.val[DDM][15]?(k<9?9+k:k-9):(k<9?k:9+(k-9));post(9,DDM,v,touch_vel(k));}
            else{int mode=keyboard_part==ORGAN?studio.val[ORGAN][36]:0;key_manual[k]=arrange_view&&keyboard_part==ORGAN?(ar_track==6?4:6):(partner_view||mode==2?4:mode==1?6:0);post(key_manual[k],keyboard_part,note,touch_vel(k));key_part[k]=keyboard_part;key_note[k]=note;}
        }
        if(on&&was&&key_part[k]==MAKER){
            int pressure=touch_pressure(k);if(pressure!=last_pressure[k]){post(8,MAKER,key_note[k],pressure);last_pressure[k]=pressure;}
        }
        if(!on&&was&&key_part[k]<MACHINES)post(1+key_manual[k],key_part[k],key_note[k],0);
    }
    if(ar_changed){ar_changed=0;dirty=redraw=1;}
    
    if(down||keys!=last_keys)redraw=1;
    last_keys=keys;
}
void app_input_only(void){input_poll();}
static const char *knob_value(int m,int idx,int v,char *buf){
    static const char *const wave1[]={"Triangle","Saw","Pulse","Noise"}, *const wave2[]={"Saw","Square","Pulse","Ring"};
    static const char *const sub[]={"-1 square","-2 square","-2 pulse"},*const pwm[]={"Manual","LFO","Env"};
    static const char *const arp[]={"Off","Up","Down","Up/down"},*const shapes[]={"Triangle","Square","Random","Noise"};
    static const char *const varia[]={"A","B","A / B","Fill 4","Fill 8","Fill 16"};
    static const char *const mono_names[]={"Tuba","Trombone","Trumpet","Sax","Clarinet","Oboe","Flute","Piccolo","Violin","Accordion","E.Bass","E.Guitar","Free"};
    static const char *const poly_names[]={"Piano 1","Piano 2","Piano 3","Brass"},*const key_names[]={"Organ","Piano","Harpsichord"};
    static const char *const styles[]={"Off","Bossa Nova","Samba","Cha Cha","Beguine","Rumba","Afro","Shake","Rhythm & Blues","Swing","Fox Trot","Slow Rock","March","Tango","Jazz Waltz","Waltz"};
    if(m==MS&&idx==0)return wave1[v];
    if(m==MS&&idx==4)return wave2[v];
    if(m==ORGAN&&idx==36){static const char *const modes[]={"Split","Upper","Lower"};return modes[v];}
    if(m==MS&&idx>=44&&idx<52){
        static const char *const sources[]={"Off","MG slope","MG pulse","EG 1","EG 2","ESP ENV","ESP TRIG","S&H","White noise","Pink noise","Wheel","Key CV","Key trigger"};
        static const char *const jacks[]={"None","VCO 1 pitch","VCO 2 pitch","VCO 1 PW","HP cutoff","LP cutoff","VCA gain"};
        return idx%2?jacks[v]:sources[v];
    }
    if(m==MS&&idx==60){static const char *const sig[]={"Pink noise","White noise","MG slope","EG 1","ESP ENV"};return sig[v];}
    if(m==MS&&idx==61){static const char *const clk[]={"MG pulse","Key trigger","ESP TRIG"};return clk[v];}
    if(m==SH&&idx==32){static const char *const modes[]={"Gate + Trig","Gate","LFO"};return modes[v];}
    if(m==SH&&idx==33){static const char *const modes[]={"Off","On","Auto"};return modes[v];}
    if(m==SH&&idx==34){static const char *const modes[]={"L","M","H"};return modes[v];}
    if(m==MS&&idx>=52&&idx<56){number(2*v-100,buf);return buf;}
    if(m==MS&&idx==40)return v?"Organ mix":"Bravissimo";
    if(m==MS&&idx==43)return v?"VCO 2":"VCO 1+2";
    if(m==MS&&idx==1){static const char *const r[]={"32 ft","16 ft","8 ft","4 ft"};return r[v];}
    if(m==MS&&idx==38)return v?"Bandpass":"Amplifier";
    if(m==MS&&idx==MS_FILTER)return v?"Late OTA":"Early K35";
    if(m==P800&&(idx==0||idx==4))return v?"Square":"Saw";
    if(m==P800&&(idx==1||idx==5)){int n=0;static const char *const ft[4]={"16","8","4","2"};buf[0]=0;
        for(int f=0;f<4;f++)if(v&(8>>f)){const char *t=ft[f];if(n)buf[n++]='+';while(*t)buf[n++]=*t++;}
        if(!n){buf[0]='-';n=1;}buf[n]=0;return buf;}
    if(m==P800&&idx==8){static const char *const iv[5]={"Unison","Min 3rd","Maj 3rd","4th","5th"};return iv[v];}
    if(m==P800&&idx==14){static const char *const kt[3]={"Off","Half","Full"};return kt[v];}
    if(m==P800&&idx==7){number(v-3,buf);return buf;}
    if(m==DDM&&(idx==1||idx==5))v++;
    if(m==DDM&&idx==12)v++;
    if(m==DDM&&idx==14)return v?"Samples":"Synth";
    if(m==DDM&&idx==15)return v?"220 first":"110 first";
    if((m==MS&&(idx==1||idx==5))||(m==SH&&idx==4)){static const char *const r[]={"16 ft","8 ft","4 ft","2 ft"};return r[v];}
    if(m==SH&&idx==5)return sub[v];
    if(m==SH&&idx==7)return pwm[v];
    if(m==SH&&idx==17)return shapes[v];
    if(m==SH&&idx==22)return arp[v];
    if(m==SH&&idx==25){static const char *const clk[]={"Studio","DR accent","LFO rate"};return clk[v];}
    if(m==DR&&idx==1)return v?"B":"A";
    if(m==DR&&idx==9)return v?"II":"I";
    if(m==DR&&idx==10)v++;
    if(m==DR&&idx==11){buf[0]=v>=8?'B':'A';buf[1]='1'+v%8;buf[2]=0;return buf;}
    if(m==ORGAN&&idx==43)return v?"Independent":"Organ level";
    if(m==ORGAN&&idx==39)return v?"Phrases":"Classic";
    if(m==ORGAN&&idx==38)return v?"5 octaves":"4 octaves";
    if(m==SR&&idx==2)return varia[v];
    if(m==ORGAN&&idx==18)return key_names[v];
    if(m==ORGAN&&(idx==20||idx==SP_RHYTHM2))return styles[v];
    if(m==ORGAN&&idx==SP_START){static const char *const st[]={"Continuous","Key + cont","Key","Hold"};return st[v];}
    if(m==ORGAN&&idx==SP_STYLE){static const char *const cs[]={"Full","Accordion","Percussive"};return cs[v];}
    // 0.7: tempo divisions, pedal position, pans, Poly-800 octave and trigger
    {static const char *const div[9]={"Off","1/16","1/8T","1/8","1/8.","1/4T","1/4","1/4.","1/2"};
     if((m==DOD&&idx==DOD_SYNC)||(m==MS&&idx==MS_MGSYNC)||(m==SH&&idx==SH_LFOSYNC)||((m==CS9||m==PT9)&&idx==FX_SYNC)||(m==P800&&idx==45))return div[v];}
    if((m==CS9||m==PT9)&&idx==FX_POSITION)return v?"Post":"Pre";
    if(m==P800&&(idx==42||idx==43)){static const char *const o[3]={"Low","Mid","High"};return o[v];}
    if(m==P800&&idx==44)return v?"Multi":"Single";
    {static const uint8_t panidx[8][2]={{MS,71},{SH,43},{DR,23},{SR,11},{ORGAN,55},{MAKER,31},{DDM,19},{P800,51}};
     for(int i=0;i<8;i++)if((m==panidx[i][0]&&idx==panidx[i][1])||(m==ORGAN&&idx==59)){
        if(v==50)return "C";buf[0]=v<50?'L':'R';number(v<50?(50-v)*2:(v-50)*2,buf+1);return buf;}}
    if(m==ORGAN&&idx==SP_BASS){static const char *const b[]={"Off","Bass","Bass guitar","Both"};return b[v];}
    if(m==MAKER&&idx==24){static const char *const dest[]={"Off","Mono VCF","Mono vibrato","Mono glide","Poly VCF"};return dest[v];}
    if(m==MAKER&&idx==8)return poly_names[v];
    if(m==MAKER&&idx==12)return mono_names[v];
    if(m==MAKER&&idx==13){static const char *const w[]={"Saw","Pulse","Sine"};return w[v];}
    if(m==DOD&&idx==4)return v?"VCO Mod":"Stock";
    if(panels[m][idx/4].knob[idx%4].max==1)return v?"On":"Off";
    if(m==DR&&idx==7)v+=45;
    if(m==DOD&&idx==0)v=vco_delay_ms();
    if(m==DOD&&idx==5)v=vco_delay_limit();
    if(m==SH&&idx==27)v-=24;
    if((m==DR&&(idx==6||idx==2))||(m==SR&&idx==1))v++;
    number(v,buf);return buf;
}
#include "instrument_ui.inc"
static void screen(void){
    if(save_view){save_screen();return;}
    if(system_view){system_screen();return;}
    if(arrange_view){ar_screen();return;}
    if(!pattern_edit&&!melody_edit){instrument_screen(studio.machine);return;}
    int m=studio.machine;char buf[16];uint16_t amber=RGB(240,166,76),mint=RGB(126,226,187);
    cv_begin(240,54,C_BLACK);
    cv_text(6,3,&FONT_XS,"VCO   /   REBOOT 0.9",amber);
    cv_text(183,3,&FONT_XS,vco_running()?"PLAY":"STOP",mint);
    cv_text(6,21,&FONT_M,m==DR&&page_no>=3?"Master recorder":titles[m],C_WHITE);cv_blit(0,0);
    cv_begin(240,138,C_BLACK);
    if(pattern_edit){
        cv_text(6,2,&FONT_B,lane_label(),amber);
        cv_text(118,2,&FONT_XS,m==DR?"BANK":m==DDM?"DDM":"VAR",C_GRAY);
        cv_text(157,2,&FONT_B,m==DDM?(sr_edit_b?"220":"110"):(m==DR?studio.val[DR][1]:sr_edit_b)?"B":"A",mint);
        number(1+(m==DR?studio.val[DR][2]:m==DDM?pattern_id():studio.val[SR][1]),buf);cv_text(184,2,&FONT_B,buf,C_WHITE);
        for(int j=0;j<grid_length();j++){int x=5+(j%8)*29,y=32+(j/8)*36;
            int on=step_on(j);
            cv_rect(x,y,26,25,on?mint:C_DIM);number(j+1,buf);cv_text(x+5,y+4,&FONT_XS,buf,on?C_BLACK:C_WHITE);
            if(j==cursor)cv_rect(x,y+26,26,3,amber);
        }
        cv_text(6,110,&FONT_XS,"REC hit    SEL rest    K4 bank",C_GRAY);
    }else if(melody_edit){
        cv_text(6,5,&FONT_M,"Sequence write",amber);number(studio.count,buf);cv_text(6,40,&FONT_M,buf,mint);
        cv_text(60,44,&FONT_S,"/ 100 steps",C_GRAY);cv_text(6,82,&FONT_S,"Key: note    REC: rest",C_WHITE);cv_text(6,105,&FONT_S,"SEL: tie    REC + OCT-: clear",C_WHITE);
    }cv_blit(0,54);
    cv_begin(240,48,C_BLACK);cv_rect(6,1,228,1,C_DIM);
    if((int32_t)(status_until-plat_ms())>0)cv_text(6,6,&FONT_B,status_text,amber);
    else if(m==ORGAN&&studio.val[MS][35]&&!vco_running())cv_text(6,6,&FONT_XS,"Hold a chord + PLAY for MS-20",mint);
    else cv_text(6,6,&FONT_XS,pattern_edit?"White keys: toggle steps":melody_edit?"SEQ: return to panel":"ALGO part    SELECT page    K1-K4 edit",C_GRAY);
    if((m==ORGAN||m==MS)&&studio.val[MS][35]){
        cv_rect(3,25,230,20,C_BLACK);cv_text(6,27,&FONT_XS,"ESP F/V",amber);
        number(vco_frequency(),buf);cv_text(59,27,&FONT_XS,buf,C_WHITE);cv_text(94,27,&FONT_XS,"Hz",C_GRAY);
        cv_text(126,27,&FONT_XS,vco_esp_gate()?"TRIG ON":"TRIG --",mint);
        cv_blit(0,192);return;
    }
    cv_text(6,27,&FONT_XS,dirty?"Edited":"VCO",amber);cv_text(66,27,&FONT_XS,"OCT",C_GRAY);number(studio.octave,buf);cv_text(94,27,&FONT_XS,buf,C_WHITE);
    cv_text(130,27,&FONT_XS,"BPM",C_GRAY);number(45+studio.val[DR][7],buf);cv_text(165,27,&FONT_XS,buf,C_WHITE);
    cv_blit(0,192);
}
void app_ui_init(void){touch_on(1);lcd_fill(0,0,240,240,C_BLACK);redraw=1;}
void app_frame(void){
    input_poll();
    // the CPU governor: up at 88 %, down again under 70 % (hysteresis), checked twice a second
    static uint32_t gov_at;
    if(plat_ms()-gov_at>500){gov_at=plat_ms();uint32_t c=plat_cpu_pct();
        if(c>88&&vco_governor<2)vco_governor++;else if(c<70&&vco_governor>0)vco_governor--;}
    if(redraw||plat_ms()>=next_refresh){screen();redraw=0;next_refresh=plat_ms()+(partner_view&&vco_running()?90:240);
        // the keys' backlight: off / half / full (GLO > SYSTEM, saved); played keys stay full
        plat_lights((vco_running()?LED_PLAY_GREEN:0)|(dirty?1u<<B_SAVE:0),last_keys,0,key_light?(1u<<NKEYS)-1:0,key_light);}
}
#ifdef PLAT_HOST
int app_expect(const char *w,int *got){
    if(!strcmp(w,"factory"))*got=factory_cursor;
    else if(!strcmp(w,"dodtime"))*got=studio.val[DOD][0];
    else if(!strcmp(w,"msdod"))*got=studio.val[MS][69];
    else if(!strcmp(w,"msmgsync"))*got=studio.val[MS][MS_MGSYNC];
    else if(!strcmp(w,"arpdod"))*got=studio.val[ORGAN][57];
    else if(!strcmp(w,"ddmbits"))*got=ddm.pattern[0][0][0];
    else if(!strcmp(w,"shcut"))*got=studio.val[SH][8];
    else if(!strcmp(w,"keylight"))*got=key_light;
    else if(!strcmp(w,"saveview"))*got=save_view;
    else if(!strcmp(w,"system"))*got=system_view;
    else if(!strcmp(w,"partner"))*got=partner_view;
    else if(!strcmp(w,"users"))*got=user_count(bank_of(studio.machine,partner_view));
    else if(!strcmp(w,"ddmstep0"))*got=ddm.pattern[0][studio.val[DDM][1]][0];
    else if(!strcmp(w,"drlen"))*got=studio.dr_length[0];
    else if(!strcmp(w,"bars"))*got=studio.arr.bars;
    else if(!strcmp(w,"track"))*got=ar_track;
    else if(!strcmp(w,"song"))*got=studio.arr.song;
    else if(!strcmp(w,"events"))*got=studio.arr.count;
    else if(!strcmp(w,"arranger"))*got=arrange_view;
    else if(!strcmp(w,"arpatt"))*got=ar_current();
    else if(!strcmp(w,"part"))*got=studio.machine;
    else if(!strcmp(w,"length"))*got=studio.count;
    else if(!strcmp(w,"running"))*got=vco_running();
    else if(!strcmp(w,"page"))*got=page_no;
    else if(!strcmp(w,"live"))*got=live_page;
    else if(!strcmp(w,"focus"))*got=focus_knob;
    else if(!strcmp(w,"delayms"))*got=vco_delay_ms();
    else if(!strcmp(w,"feedback"))*got=studio.val[DOD][1];
    else if(!strcmp(w,"grid"))*got=pattern_edit;
    else if(!strcmp(w,"dirty"))*got=dirty;
    else if(!strcmp(w,"stepmask"))*got=studio.kit[0][0][0];
    else return 0;
    return 1;
}
#endif
