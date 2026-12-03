// SPDX-License-Identifier: MPL-2.0
#include "engine.h"
static uint32_t last_keys,last_buttons,next_refresh;
static uint8_t page_no, pattern_edit, lane, cursor, sr_edit_b, key_part[NKEYS], key_note[NKEYS], key_manual[NKEYS];
static uint8_t last_pressure[NKEYS];
static uint8_t keyboard_part, melody_edit, dirty, redraw=1;
static const uint8_t partner_pages[]={5,10,6,7,8};
static int factory_cursor=-1;
static uint8_t partner_view,partner_page;
static uint8_t live_page=1,focus_knob;
static const uint8_t performance_controls[6][4]={
    {8,10,11,39},{8,9,10,23},{0,7,5,3},{0,1,4,3},{36,37,16,19},{0,1,7,23}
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
static void midi_events(void){
    uint32_t packet;int port;
    while(plat_midi_in(&packet,&port)){
        int st=(packet>>8)&255,cmd=st>>4,ch=st&15,n=(packet>>16)&127,v=(packet>>24)&127;
        int m=ch==0?MS:ch==1?SH:ch==2?ORGAN:ch==3?MAKER:ch==4?ORGAN:ch==9?DR:ch==10?SR:-1;
        if(m<0)continue;
        if(cmd==14)vco_bend(m,n+(v<<7));
        if(cmd==11&&n==1)vco_wheel(m,v);
        if(m==MAKER&&(cmd==10||cmd==13))vco_pressure(cmd==13?-1:n,cmd==13?n:v);
        if(cmd==11&&(n==120||n==123)){vco_silence();continue;}
        if(cmd==9&&v){
            if(m==DR||m==SR){int l=midi_lane(m,n);if(l>=0){ar_input(m,l,v);vco_hit(m-DR,l,v/127.0f);}}
            else {ar_input(ch==4?6:m,n,v);vco_note(m,n,v,ch==4?1:ch==2?2:0);}
        }else if(cmd==8||cmd==9){ar_input(ch==4?6:m,n,0);vco_release(m,n,ch==4?1:ch==2?2:0);}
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
    }
    midi_events();vco_render(lr,n,master);
}
void app_panic(void){rd=wr;vco_silence();}
void app_init(void){
    // Version 0.1 used 8 rows of 56 bytes, followed by the same pattern/song payload.
    static uint8_t saved[sizeof(Studio)];
    int len=plat_store_load(OBJ_SETTINGS,saved,sizeof saved);
    vco_defaults();
    if(len==(int)sizeof studio)__builtin_memcpy(&studio,saved,sizeof studio);
    else if(len==1344&&saved[0]==0x31&&saved[1]==0x4f&&saved[2]==0x43&&saved[3]==0x56){
        const unsigned knobs[]={56,28,20,4,40,28,8,4};
        for(int m=0;m<8;m++)__builtin_memcpy(studio.val[m],saved+4+56*m,knobs[m]);
        __builtin_memcpy((uint8_t *)&studio+__builtin_offsetof(Studio,kit),saved+452,889);
        if(studio.val[SH][17]==2)studio.val[SH][17]=1;
        else if(studio.val[SH][17]==3)studio.val[SH][17]=2;
    }
    if(!vco_valid())vco_defaults();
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
    return studio.val[SR][1]*2+sr_edit_b;
}
static int grid_length(void){return studio.machine==DR?studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]:studio.val[SR][1]>=6?12:16;}
static void set_step(int step,int mode){
    uint8_t *mask=&studio.kit[studio.machine-DR][pattern_id()][step];int bit=1<<lane;
    if(mode==2)*mask^=bit;else if(mode)*mask|=bit;else *mask&=~bit;
    if((*mask&bit)&&lane<6&&!vco_running())post(2,studio.machine-DR,lane,0);
    dirty=redraw=1;
}
static void seq_push(int val){
    if(studio.count==STEPS){app_say("100 steps full","");return;}
    studio.melody[studio.count++]=val;dirty=redraw=1;
}
#include "arranger_ui.inc"
static void input_poll(void){
    static const uint8_t white[16]=PLAT_WHITE_KEYS;
    touch_poll();
    uint32_t buttons=plat_buttons(),down=buttons&~last_buttons,keys=touch_keys();
    last_buttons=buttons;
    int m=studio.machine;
    int d=plat_enc(EN_ALGO);
    if(d){
        int slot=arrange_view?MACHINES+1:partner_view?ORGAN+1:m+(m>ORGAN);
        int next=set_value(slot,d,MACHINES+1);
        if(next==MACHINES+1){arrange_view=1;arrange_song=0;}
        else{if(arrange_view){ar_armed=0;ar_close_recording();}arrange_view=0;select_part(next>ORGAN?next-1:next);m=studio.machine;
            if(next==ORGAN+1){partner_view=1;partner_page=0;live_page=0;page_no=partner_pages[0];}}
    }
    if((down&(1u<<B_SEQ))&&((buttons&(1u<<B_HOME))||(!arrange_view&&m!=DR&&m!=SR&&m!=SH))){
        arrange_view=1;arrange_song=0;down&=~((1u<<B_SEQ)|(1u<<B_HOME));redraw=1;
    }else if(arrange_view&&(down&(1u<<B_HOME))){
        arrange_view=ar_armed=0;ar_close_recording();select_part(studio.machine);
    }
    if(arrange_view){
        int delta[4];for(int i=0;i<4;i++)delta[i]=plat_enc(EN_K1+i);
        ar_panel(down,plat_enc(EN_SELECT),plat_enc(EN_PRESET),delta);
        if(down&(1u<<B_PLAY))post(3,0,0,!vco_running());
        if(down&(1u<<B_OCTDN))studio.octave=clamp(studio.octave-1,-3,3);
        if(down&(1u<<B_OCTUP))studio.octave=clamp(studio.octave+1,-3,3);
        goto keys_input;
    }
    if(down&(1u<<B_HOME)){select_part(studio.machine>=DOD?keyboard_part:studio.machine);m=studio.machine;app_say("V.C.O. REBOOT","0.5");}
    if(down&(1u<<B_FX)){select_part(m>=DOD&&m<PT9?m+1:DOD);m=studio.machine;}
    if(down&(1u<<B_GLO)){
        int next=m==DR&&page_no==3?4:m==DR&&page_no==4?1:3;
        uint8_t playable=keyboard_part;select_part(DR);keyboard_part=playable;m=DR;page_no=next;live_page=0;
    }
    if(down&(1u<<B_ENV)){if(m==MS||m==SH||m==MAKER){live_page=0;page_no=m==MAKER?4:3;pattern_edit=melody_edit=0;}}
    if(down&(1u<<B_LFO)){if(m==MS||m==SH){live_page=0;page_no=4;pattern_edit=melody_edit=0;}}
    if(down&(1u<<B_ARP)){if(m==ORGAN){factory_cursor=-1;if(partner_view)select_part(ORGAN);else{partner_view=1;partner_page=0;live_page=0;page_no=partner_pages[0];}redraw=1;}if(m==SH){studio.val[SH][22]=(studio.val[SH][22]+1)%4;live_page=0;page_no=5;dirty=1;}}
    if(down&(1u<<B_SEQ)){
        live_page=0;
        if(m==DR||m==SR){pattern_edit=!pattern_edit;lane=cursor=0;}
        else if(m==SH){melody_edit=!melody_edit;page_no=6;}
        else app_say("SEQ on DR, SR or SH","");
    }
    if(partner_view&&(down&(1u<<B_EDIT))){partner_page=(partner_page+1)%5;page_no=partner_pages[partner_page];focus_knob=0;}
    else if(down&(1u<<B_EDIT)){pattern_edit=melody_edit=0;page_no=live_page?0:(page_no+1)%pages[m];live_page=0;focus_knob=0;}
    if(down&(1u<<B_SEL)){
        if(!pattern_edit&&!melody_edit&&(m==ORGAN||m==MS)){
            int linked=!studio.val[MS][35];studio.val[MS][35]=studio.val[MS][34]=linked;
            studio.val[ORGAN][37]=linked?0:82;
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
    if(down&(1u<<B_PLAY))post(3,0,0,!vco_running());
    if(down&(1u<<B_OCTDN)){if(melody_edit&&buttons&(1u<<B_REC)){studio.count=0;app_say("Sequence cleared","");}else studio.octave=clamp(studio.octave-1,-3,3);dirty=1;}
    if(down&(1u<<B_OCTUP)){studio.octave=clamp(studio.octave+1,-3,3);dirty=1;}
    d=plat_enc(EN_SELECT);
    int preset=plat_enc(EN_PRESET);
    if(d||preset)redraw=1;
    int bank=partner_view?MACHINES:m;
    int bank_size=factory_count(bank);
    if(preset&&!pattern_edit&&!melody_edit&&bank_size){
        int next=(factory_cursor<0&&preset<0?0:factory_cursor)+preset;
        factory_cursor=((next%bank_size)+bank_size)%bank_size;
        factory_apply(bank,factory_cursor);
        app_say("Preset",factory_name(bank,factory_cursor));dirty=1;preset=0;
    }
    if(pattern_edit){
        lane=set_value(lane,d,studio.machine==DR?6:3);
        if(preset){int p=m==DR?2:1;studio.val[m][p]=set_value(studio.val[m][p],preset,7);cursor=0;dirty=1;}
    }else if(partner_view&&(d||preset)){partner_page=set_value(partner_page,d+preset,4);page_no=partner_pages[partner_page];focus_knob=0;
    }else if(d||preset){
        int next=clamp((live_page?-1:page_no)+d+preset,m<DOD?-1:0,pages[m]-1);
        live_page=next<0;page_no=live_page?0:next;focus_knob=0;
    }
    if(m==DR)studio.val[DR][6]=studio.dr_length[studio.val[DR][1]*8+studio.val[DR][2]]-1;
    for(int k=0;k<4;k++){
        int change=plat_enc(EN_K1+k);
        if(!change)continue;
        if(pattern_edit){
            if(k==0)lane=set_value(lane,change,m==DR?6:3);
            if(k==1)cursor=set_value(cursor,change,grid_length()-1);
            if(k==2){int p=m==DR?2:1;studio.val[m][p]=set_value(studio.val[m][p],change,7);cursor=0;}
            if(k==3){if(m==SR)sr_edit_b=change>0;else studio.val[DR][1]=change>0;}
        }else{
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
            else{int mode=keyboard_part==ORGAN?studio.val[ORGAN][36]:0;key_manual[k]=arrange_view&&keyboard_part==ORGAN?(ar_track==6?4:6):(partner_view||mode==2?4:mode==1?6:0);post(key_manual[k],keyboard_part,note,touch_vel(k));key_part[k]=keyboard_part;key_note[k]=note;}
        }
        if(on&&was&&key_part[k]==MAKER){
            int pressure=touch_pressure(k);if(pressure!=last_pressure[k]){post(8,MAKER,key_note[k],pressure);last_pressure[k]=pressure;}
        }
        if(!on&&was&&key_part[k]<MACHINES)post(1+key_manual[k],key_part[k],key_note[k],0);
    }
    if(ar_changed){ar_changed=0;dirty=redraw=1;}
    if(down&(1u<<B_SAVE)){
        if(ar_armed&&vco_running()){app_say("Stop recording to save","");last_keys=keys;return;}
        int ok=plat_store_save(OBJ_SETTINGS,&studio,sizeof studio)==0;
        if(ok)dirty=0;
        app_say(ok?"Studio saved":"Save failed","");
    }
    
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
    static const char *const styles[]={"Off","Bossa Nova","Samba","Cha Cha","Beguine","Rumba","Afro","Shake","R&B","Swing","Fox Trot","Slow Rock","March","Tango","Jazz Waltz","Waltz"};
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
    if(m==ORGAN&&idx==38)return v?"Layered":"Staggered";
    if(m==SR&&idx==2)return varia[v];
    if(m==ORGAN&&idx==18)return key_names[v];
    if(m==ORGAN&&idx==20)return styles[v];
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
    if(arrange_view){ar_screen();return;}
    if(!pattern_edit&&!melody_edit){instrument_screen(studio.machine);return;}
    int m=studio.machine;char buf[16];uint16_t amber=RGB(240,166,76),mint=RGB(126,226,187);
    cv_begin(240,54,C_BLACK);
    cv_text(6,3,&FONT_XS,"VCO   /   REBOOT 0.5",amber);
    cv_text(183,3,&FONT_XS,vco_running()?"PLAY":"STOP",mint);
    cv_text(6,21,&FONT_M,m==DR&&page_no>=3?"Master recorder":titles[m],C_WHITE);cv_blit(0,0);
    cv_begin(240,138,C_BLACK);
    if(pattern_edit){
        cv_text(6,2,&FONT_B,lane_name[m-DR][lane],amber);
        cv_text(118,2,&FONT_XS,m==DR?"BANK":"VAR",C_GRAY);
        cv_text(157,2,&FONT_B,(m==DR?studio.val[DR][1]:sr_edit_b)?"B":"A",mint);
        number(1+studio.val[m][m==DR?2:1],buf);cv_text(184,2,&FONT_B,buf,C_WHITE);
        for(int j=0;j<grid_length();j++){int x=5+(j%8)*29,y=32+(j/8)*36;
            int on=studio.kit[m-DR][pattern_id()][j]&(1<<lane);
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
    if(redraw||plat_ms()>=next_refresh){screen();redraw=0;next_refresh=plat_ms()+240;
        plat_lights((vco_running()?LED_PLAY_GREEN:0)|(dirty?1u<<B_SAVE:0),last_keys,0,0,0);}
}
#ifdef PLAT_HOST
int app_expect(const char *w,int *got){
    if(!strcmp(w,"factory"))*got=factory_cursor;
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
