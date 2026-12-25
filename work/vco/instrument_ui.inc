// SPDX-License-Identifier: MPL-2.0
#include "frontpanels.h"
#include "frontpanels06.h"
static void slot_text(int x,int y,const char *label,uint16_t color){
    char buf[32];label_copy(buf,label,sizeof buf);
    int len=0;while(buf[len])len++;
    if(text_w(&FONT_XS,buf)<=54){cv_text(x,y,&FONT_XS,buf,color);return;}
    while(len>1&&text_w(&FONT_T,buf)>54)buf[--len]=0;
    cv_text(x,y+1,&FONT_T,buf,color);
}
static void instrument_screen(int m){
    // the photographs keep the 0.5 order (ten sections, then the cassette); 0.6 adds two without one yet
    int art=m==DR&&!live_page&&page_no>=3?MACHINES:m;
    int pic=art==MACHINES?10:m<DDM?m:m>=DOD?m-2:-1;
    const uint16_t *palette=pic>=0?panel_pal[pic]:0;const uint8_t *pixels=pic>=0?panel_pixels[pic]:0;
    // 0.6: the SuperPartner/Bravissimo panel (the Reverb listing MatrixSynth showed) and the Hammond tank Mario sent
    if(partner_view){palette=pal_bravissimo;pixels=pixels_bravissimo;}
    else if(m==SPRING){palette=pal_spring;pixels=pixels_spring;}
    // 0.7: Mario's DDM and Poly-800 photographs (the DDM shown is the one being edited)
    else if(m==DDM){palette=sr_edit_b?pal_ddm220:pal_ddm110;pixels=sr_edit_b?pixels_ddm220:pixels_ddm110;}
    else if(m==P800){palette=pal_poly800;pixels=pixels_poly800;}
    const uint16_t mint=RGB(126,226,187),gold=RGB(240,166,76);
    char digits[12],value[20];
    cv_begin(240,30,C_BLACK);
    cv_text(6,3,(m==SR||m==MAKER)?&FONT_B:&FONT_M,art==MACHINES?"Cassette master":partner_view?"Bravissimo!":titles[m],C_WHITE);
    if(live_page)cv_text(205,7,&FONT_XS,"LIVE",gold);
    else{number(partner_view?partner_page+1:page_no+1,digits);int end=cv_text(191,8,&FONT_XS,digits,gold);
        end=cv_text(end,8,&FONT_XS,"/",C_GRAY);number(partner_view?PARTNER_PAGES:pages[m],digits);cv_text(end,8,&FONT_XS,digits,C_GRAY);}
    // 0.7: the Bravissimo's three line lamps (I, II, III), lit as each line plays, as on the panel
    if(partner_view)for(int l=0;l<3;l++){
        float b=vco_brav_led(l);int on=studio.val[ORGAN][24+4*l];
        uint16_t c=!on?C_DIM:b>0.25f?RGB(255,60,40):RGB(90,24,20);
        cv_rect(150+12*l,10,8,8,c);
    }
    // 0.8: the yellow ON switch, lit on the first beat of each bar
    if(partner_view){float b=vco_partner_lamp();cv_rect(132,10,8,8,b>0.3f?RGB(255,210,40):RGB(80,66,14));}
    cv_blit(0,0);cv_begin(240,80,C_BLACK);
    if(partner_view){
        const uint8_t *o=studio.val[ORGAN];
        for(int lane=0;lane<2;lane++){
            int idx=lane?SP_RHYTHM2:20,st=o[idx],y=lane*24,beat=vco_partner_beat(lane);
            int active=st&&(!lane||(o[20]&&st!=o[20]));
            uint16_t col=active?(lane?mint:gold):C_GRAY;
            cv_rect(3,y,234,22,RGB(21,29,30));
            cv_text(8,y+3,&FONT_S,lane?"B":"A",col);
            cv_text(26,y+3,&FONT_S,knob_value(ORGAN,idx,st,value),active?C_WHITE:C_GRAY);
            if(active)for(int j=0;j<(st>=14?3:4);j++)
                cv_rect(162+18*j,y+6,14,10,j+1==beat?col:RGB(54,65,66));
        }
        number(45+studio.val[DR][7],digits);
        int end=cv_text(6,54,&FONT_M,digits,C_WHITE);
        cv_text(end+3,59,&FONT_XS,"BPM",C_GRAY);
        cv_text(81,56,&FONT_S,knob_value(ORGAN,SP_START,o[SP_START],value),mint);
        cv_text(192,56,&FONT_S,!vco_running()?"STOP":!o[20]?"OFF":vco_partner_beat(0)?"PLAY":"WAIT",gold);
    }else if(pixels)for(unsigned i=0;i<240*80;i++)cv_px[i]=palette[pixels[i]];
    else{   // DDM and Poly-800: a drawn front, black with the maker's band, until there are photographs
        uint16_t band=m==DDM?RGB(196,40,36):RGB(70,120,190);
        cv_rect(0,6,240,68,RGB(24,24,26));cv_rect(0,58,240,6,band);
        cv_text(12,14,&FONT_M,"KORG",C_WHITE);
        cv_text(92,20,&FONT_B,m==DDM?"DDM-110 / DDM-220":"POLY-800",band);
        cv_text(12,38,&FONT_XS,m==DDM?"Super Drums  /  Super Percussion":"Programmable Polyphonic Synthesizer",C_GRAY);
    }
    cv_blit(0,30);cv_begin(240,130,C_BLACK);
    cv_text(5,1,&FONT_B,live_page?"Performance":panels[m][page_no].label,gold);
    for(int k=0;k<4;k++){
        int idx=panel_index(m,k),x=k*60+3;
        if(partner_view&&page_no==12&&k==3){
            uint16_t c=k==focus_knob?gold:mint;
            number(45+studio.val[DR][7],digits);
            cv_rect(x-3,23,1,58,C_DIM);cv_text(x,21,&FONT_XS,"K4",c);
            slot_text(x,38,"BPM",C_WHITE);slot_text(x,54,digits,c);
            cv_rect(x,75,52,2,C_DIM);int w=studio.val[DR][7]*52/255;if(w)cv_rect(x,75,w,2,c);
            continue;
        }
        const Knob *ctrl=&panels[m][idx/4].knob[idx%4];if(!ctrl->label)continue;
        int v=studio.val[m][idx];uint16_t col=k==focus_knob?gold:mint;
        char key[3]={'K',(char)('1'+k),0};
        if(k)cv_rect(x-3,23,1,58,C_DIM);
        cv_text(x,21,&FONT_XS,key,col);slot_text(x,38,ctrl->label,C_WHITE);
        slot_text(x,54,knob_value(m,idx,v,value),col);
        cv_rect(x,75,52,2,C_DIM);int w=v*52/ctrl->max;if(w)cv_rect(x,75,w,2,col);
    }
    int idx=panel_index(m,focus_knob);const Knob *c=&panels[m][idx/4].knob[idx%4];
    if(partner_view&&page_no==12&&focus_knob==3){
        cv_text(5,82,&FONT_S,"Master tempo",C_WHITE);
        number(45+studio.val[DR][7],digits);cv_text(235-text_w(&FONT_S,digits),82,&FONT_S,digits,gold);
    }else if(c->label){
        const char *v=knob_value(m,idx,studio.val[m][idx],value);
        cv_text(5,82,&FONT_S,c->label,C_WHITE);cv_text(235-text_w(&FONT_S,v),82,&FONT_S,v,gold);
    }
    cv_rect(5,102,230,1,C_DIM);
    if((int32_t)(status_until-plat_ms())>0)cv_text(5,106,&FONT_XS,status_text,gold);
    else if(m==DOD){
        number(vco_delay_ms(),digits);int end=cv_text(5,107,&FONT_XS,digits,mint);
        cv_text(end+3,107,&FONT_XS,"ms",C_GRAY);
        if(vco_delay_ms()>300){number(2048000/vco_delay_ms(),digits);end=cv_text(61,107,&FONT_XS,"Clock",C_GRAY);
            end=cv_text(end+4,107,&FONT_XS,digits,gold);cv_text(end+3,107,&FONT_XS,"Hz",C_GRAY);}
        cv_text(185,107,&FONT_XS,studio.val[DOD][4]?"VCO MOD":"STOCK",mint);
    }else if(partner_view){cv_text(5,107,&FONT_XS,!studio.val[ORGAN][21]&&!studio.val[ORGAN][22]&&!studio.val[ORGAN][23]?"PRESET: load accompaniment":"EDIT: pages   BPM: page 3 K4",mint);
    }else if((m==MS||m==ORGAN)&&studio.val[MS][35]){
        cv_text(5,107,&FONT_XS,"ESP",mint);number(vco_frequency(),digits);
        int end=cv_text(30,107,&FONT_XS,digits,C_WHITE);cv_text(end+3,107,&FONT_XS,"Hz",C_GRAY);
        cv_text(110,107,&FONT_XS,"SEL manual",gold);
    }else cv_text(5,107,&FONT_XS,m>=DOD?"FX next    HOME instrument":"ALGO instrument    SELECT page",C_GRAY);
    cv_blit(0,110);
}
