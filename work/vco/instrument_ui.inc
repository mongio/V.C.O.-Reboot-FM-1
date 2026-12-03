// SPDX-License-Identifier: MPL-2.0
#include "frontpanels.h"
static void slot_text(int x,int y,const char *label,uint16_t color){
    char buf[32];label_copy(buf,label,sizeof buf);
    int len=0;while(buf[len])len++;
    if(text_w(&FONT_XS,buf)<=54){cv_text(x,y,&FONT_XS,buf,color);return;}
    while(len>1&&text_w(&FONT_T,buf)>54)buf[--len]=0;
    cv_text(x,y+1,&FONT_T,buf,color);
}
static void instrument_screen(int m){
    int art=m==DR&&!live_page&&page_no>=3?MACHINES:m;
    const uint16_t *palette=panel_pal[art];const uint8_t *pixels=panel_pixels[art];
    const uint16_t mint=RGB(126,226,187),gold=RGB(240,166,76);
    char digits[12],value[20];
    cv_begin(240,30,C_BLACK);
    cv_text(6,3,(m==SR||m==MAKER)?&FONT_B:&FONT_M,art==MACHINES?"Cassette master":partner_view?"Bravissimo!":titles[m],C_WHITE);
    if(live_page)cv_text(205,7,&FONT_XS,"LIVE",gold);
    else{number(partner_view?partner_page+1:page_no+1,digits);int end=cv_text(191,8,&FONT_XS,digits,gold);
        end=cv_text(end,8,&FONT_XS,"/",C_GRAY);number(partner_view?5:pages[m],digits);cv_text(end,8,&FONT_XS,digits,C_GRAY);}
    cv_blit(0,0);cv_begin(240,80,C_BLACK);
    for(unsigned i=0;i<240*80;i++)cv_px[i]=palette[pixels[i]];
    cv_blit(0,30);cv_begin(240,130,C_BLACK);
    cv_text(5,1,&FONT_B,live_page?"Performance":panels[m][page_no].label,gold);
    for(int k=0;k<4;k++){
        int idx=panel_index(m,k),x=k*60+3;
        const Knob *ctrl=&panels[m][idx/4].knob[idx%4];if(!ctrl->label)continue;
        int v=studio.val[m][idx];uint16_t col=k==focus_knob?gold:mint;
        char key[3]={'K',(char)('1'+k),0};
        if(k)cv_rect(x-3,23,1,58,C_DIM);
        cv_text(x,21,&FONT_XS,key,col);slot_text(x,38,ctrl->label,C_WHITE);
        slot_text(x,54,knob_value(m,idx,v,value),col);
        cv_rect(x,75,52,2,C_DIM);int w=v*52/ctrl->max;if(w)cv_rect(x,75,w,2,col);
    }
    int idx=panel_index(m,focus_knob);const Knob *c=&panels[m][idx/4].knob[idx%4];
    if(c->label){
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
    }else if(partner_view){cv_text(5,107,&FONT_XS,"PLAY rhythm   Lower keys: chord",mint);
    }else if((m==MS||m==ORGAN)&&studio.val[MS][35]){
        cv_text(5,107,&FONT_XS,"ESP",mint);number(vco_frequency(),digits);
        int end=cv_text(30,107,&FONT_XS,digits,C_WHITE);cv_text(end+3,107,&FONT_XS,"Hz",C_GRAY);
        cv_text(110,107,&FONT_XS,"SEL manual",gold);
    }else cv_text(5,107,&FONT_XS,m>=DOD?"FX next    HOME instrument":"ALGO instrument    SELECT page",C_GRAY);
    cv_blit(0,110);
}
