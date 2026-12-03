// SPDX-License-Identifier: MPL-2.0

static const char *const track_names[]={"MS-20","SH-101","DR-110","SR-88","110R upper","Soundmaker","110R lower"};
static void ar_panel(uint32_t down,int sel,int pre,int delta[4]){
    Arrangement *a=&studio.arr;
    if(down&(1u<<B_SEQ))arrange_song=!arrange_song;
    if(down&(1u<<B_REC)){if(ar_armed)ar_close_recording();ar_armed=!ar_armed;}
    if(arrange_song){
        a->song=set_value(a->song,delta[0],1);
        ar_bar=set_value(ar_bar,sel+delta[1],31);
        a->chain[ar_bar]=set_value(a->chain[ar_bar],pre+delta[2],7);
        a->bars=1+set_value(a->bars-1,delta[3],31);
        if(down&(1u<<B_SEL))a->bars=ar_bar+1;
    }else{
        ar_track=set_value(ar_track,sel+delta[0],6);
        keyboard_part=ar_track==6?ORGAN:ar_track;
        a->pattern=set_value(a->pattern,pre+delta[1],7);
        a->length[a->pattern]=1+set_value(a->length[a->pattern]-1,delta[3],31);
        ar_cursor=set_value(ar_cursor,delta[2],a->length[a->pattern]-1);
        if(down&(1u<<B_SEL))a->mute^=1u<<ar_track;
        if(down&(1u<<B_EDIT)){if(vco_running())app_say("Stop to erase step","");else ar_erase();}
    }
    if(sel||pre||delta[0]||delta[1]||delta[2]||delta[3]||down){dirty=redraw=1;}
}
static void ar_textnum(int x,int y,const char *label,int v){
    char num[12];number(v,num);int end=cv_text(x,y,&FONT_XS,label,C_GRAY);cv_text(end+4,y,&FONT_B,num,C_WHITE);
}
static void ar_screen(void){
    Arrangement *a=&studio.arr;uint16_t mint=RGB(126,226,187),gold=RGB(240,166,76);
    cv_begin(240,102,C_BLACK);
    cv_text(5,2,&FONT_XS,"VCO STUDIO  /  MULTITRACK",gold);
    cv_text(6,23,&FONT_M,arrange_song?"Song chain":track_names[ar_track],C_WHITE);
    cv_text(177,4,&FONT_B,ar_armed?"REC":vco_running()?"PLAY":"STOP",ar_armed?RGB(249,106,82):mint);
    if(arrange_song){
        ar_textnum(5,58,"Bar",ar_bar+1);ar_textnum(78,58,"Pattern",a->chain[ar_bar]+1);ar_textnum(169,58,"End",a->bars);
        cv_text(5,82,&FONT_XS,a->song?"Song playback":"Pattern playback",mint);
    }else{
        ar_textnum(5,56,"Pat",ar_current()+1);ar_textnum(79,56,"Step",ar_position()+1);ar_textnum(163,56,"Len",a->length[ar_current()]);
        cv_text(5,81,&FONT_XS,(a->mute&(1u<<ar_track))?"TRACK MUTED":"Track active",mint);ar_textnum(118,81,"Events",a->count);
    }
    cv_blit(0,0);cv_begin(240,138,C_BLACK);
    for(int i=0;i<32;i++){
        int x=4+(i%8)*29,y=3+(i/8)*17;char n[6];uint16_t col=C_LINE;
        if(arrange_song){if(i<a->bars)col=C_DIM;number(a->chain[i]+1,n);}
        else{if(i<a->length[ar_current()])col=C_DIM;for(int e=0;e<a->count;e++){ArrNote *ev=&a->notes[e];if(ev->pattern==ar_current()&&ev->track==ar_track&&ev->step==i){col=mint;break;}}number(i+1,n);}
        cv_rect(x,y,26,15,col);cv_text(x+5,y,&FONT_T,n,col==mint?C_BLACK:C_WHITE);
        if(i==(arrange_song?(int)ar_bar:ar_position()))cv_rect(x,y+13,26,2,gold);
    }
    cv_text(5,78,&FONT_XS,arrange_song?"K1 play mode   K2 bar   K3 pattern":"K1 track   K2 pattern   K3 step   K4 len",C_WHITE);
    cv_text(5,95,&FONT_XS,arrange_song?"K4 song length   SEL end here":"REC arm   SEL mute   EDIT erase step",C_GRAY);
    cv_text(5,113,&FONT_XS,ar_full?"Event memory full": "SEQ pattern/song    HOME exit",ar_full?gold:mint);
    cv_blit(0,102);
}
