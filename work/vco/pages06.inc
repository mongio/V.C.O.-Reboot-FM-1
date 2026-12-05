// SPDX-License-Identifier: MPL-2.0
// 0.6 pages: SAVE held (the save page: a named user preset of the instrument, or a named scene) and GLO (SYSTEM:
// processor, battery, version, the keys' backlight, the scenes).
static uint8_t save_view,save_target,save_slot,save_cursor,system_view;
static char save_name[NAME_LEN+1];
static uint32_t save_down_at;
static char preset_name[NAME_LEN+1]="";
static uint32_t cpu_peak,cpu_peak_at;
static const char charset[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./&'";
static int char_index(char c){for(int i=0;charset[i];i++)if(charset[i]==c)return i;return 0;}
static void name_set(char *dst,const char *src){int i=0;for(;i<NAME_LEN&&src&&src[i];i++)dst[i]=src[i]>='a'&&src[i]<='z'?src[i]-32:src[i];for(;i<NAME_LEN;i++)dst[i]=' ';dst[NAME_LEN]=0;}
static void name_trim(char *dst,const char *src){int n=NAME_LEN;while(n&&src[n-1]==' ')n--;__builtin_memcpy(dst,src,n);dst[n]=0;}
static void save_open(void){
    save_view=1;save_target=0;save_cursor=0;
    int bank=bank_of(studio.machine,partner_view);save_slot=0;
    for(int i=0;i<USER_SLOTS;i++)if(!user_bank[bank].used[i]){save_slot=i;break;}
    if(preset_name[0])name_set(save_name,preset_name);else{char b[NAME_LEN+1];name_set(b,"PRESET");b[7]='0'+(save_slot+1)/10;b[8]='0'+(save_slot+1)%10;name_set(save_name,b);}
    redraw=1;
}
static void save_input(uint32_t down,int sel,int pre,int delta[4]){
    if(delta[0]){save_target=delta[0]>0;save_slot=clamp(save_slot,0,save_target?SCENES-1:USER_SLOTS-1);}
    if(delta[1])save_slot=set_value(save_slot,delta[1],save_target?SCENES-1:USER_SLOTS-1);
    if(delta[2]||sel)save_cursor=set_value(save_cursor,delta[2]+sel,NAME_LEN-1);
    if(delta[3]||pre){int n=sizeof charset-1,c=(char_index(save_name[save_cursor])+delta[3]+pre)%n;save_name[save_cursor]=charset[c<0?c+n:c];}
    if(down&(1u<<B_SAVE)){
        int ok;
        if(save_target)ok=scene_store(save_slot,save_name);
        else ok=user_store(bank_of(studio.machine,partner_view),save_slot,save_name);
        if(ok){name_trim(preset_name,save_name);save_all();dirty=0;}
        save_view=0;app_say(ok?(save_target?"Scene saved":"Preset saved"):"Save failed",ok?preset_name:"");
    }else if(down&~(1u<<B_SAVE))save_view=0;
    redraw=1;
}
static void save_screen(void){
    uint16_t amber=RGB(240,166,76),mint=RGB(126,226,187);char buf[24];
    int bank=bank_of(studio.machine,partner_view);
    cv_begin(240,96,C_BLACK);
    cv_text(6,3,&FONT_XS,"SAVE",amber);
    cv_text(6,21,&FONT_M,save_target?"Scene":partner_view?"Bravissimo!":titles[studio.machine],C_WHITE);
    number(save_slot+1,buf);int end=cv_text(6,60,&FONT_B,save_target?"Scene ":"User ",C_GRAY);end=cv_text(end,60,&FONT_B,buf,mint);
    int used=save_target?scene_load(save_slot,&scene_tmp):user_bank[bank].used[save_slot];
    cv_text(end+10,62,&FONT_XS,used?"replaces":"empty",used?amber:C_GRAY);
    cv_blit(0,0);
    cv_begin(240,96,C_BLACK);
    for(int i=0;i<NAME_LEN;i++){
        int x=6+i*23;char c[2]={save_name[i]==' '?'_':save_name[i],0};
        cv_rect(x,6,20,30,i==save_cursor?amber:C_DIM);cv_text(x+5,12,&FONT_B,c,i==save_cursor?C_BLACK:C_WHITE);
    }
    cv_text(6,48,&FONT_XS,"K1 preset/scene  K2 slot",C_WHITE);
    cv_text(6,64,&FONT_XS,"K3 / SELECT cursor  K4 / PRESET letter",C_WHITE);
    cv_text(6,80,&FONT_XS,"SAVE store    any other key cancels",mint);
    cv_blit(0,96);
    cv_begin(240,48,C_BLACK);cv_blit(0,192);
}
// SYSTEM (GLO): the CPU (now and its peak over 3 s), the battery, the version, the keys' light, the scenes
static void system_input(uint32_t down,int pre,int delta[4]){
    if(delta[0]){key_light=(uint8_t)set_value(key_light,delta[0],2);dirty=1;}
    if(pre)scene_cursor=(uint8_t)set_value(scene_cursor,pre,SCENES-1);
    if(down&(1u<<B_SEL)){
        if(scene_apply(scene_cursor)){name_trim(preset_name,scene_tmp.name);app_say("Scene",preset_name);dirty=1;}
        else app_say("Empty scene","SAVE held stores one");
    }
    redraw=1;
}
static void system_screen(void){
    uint16_t amber=RGB(240,166,76),mint=RGB(126,226,187);char buf[24],nm[NAME_LEN+1];
    uint32_t cpu=plat_cpu_pct();
    if(cpu>cpu_peak||plat_ms()-cpu_peak_at>3000){cpu_peak=cpu;cpu_peak_at=plat_ms();}
    cv_begin(240,120,C_BLACK);
    cv_text(6,3,&FONT_XS,"GLOBAL / SYSTEM",amber);
    cv_text(6,21,&FONT_M,"V.C.O. Reboot 0.7",C_WHITE);
    number((int)cpu,buf);int end=cv_text(6,52,&FONT_XS,"CPU",C_GRAY);end=cv_text(end+6,52,&FONT_B,buf,cpu>85?amber:mint);
    end=cv_text(end,52,&FONT_XS,"%  peak",C_GRAY);number((int)cpu_peak,buf);cv_text(end+6,52,&FONT_B,buf,cpu_peak>85?amber:mint);
    if(vco_governor){end=cv_text(end+10,52,&FONT_XS,"governor",amber);number(vco_governor,buf);cv_text(end+4,52,&FONT_XS,buf,amber);}
    cv_rect(6,72,228,4,C_DIM);cv_rect(6,72,(int)(cpu>100?228:cpu*228/100),4,cpu>85?amber:mint);
    int bat=plat_battery();static const char *const bars[]={"empty","1/3","2/3","full","USB"};
    end=cv_text(6,84,&FONT_XS,"Battery",C_GRAY);cv_text(end+6,84,&FONT_XS,bat<0?"--":bars[bat>4?4:bat],C_WHITE);
    static const char *const lights[]={"off","half","full"};
    end=cv_text(126,84,&FONT_XS,"K1 key light",C_GRAY);cv_text(end+6,84,&FONT_XS,lights[key_light],mint);
    cv_text(6,102,&FONT_XS,ddm_has_samples?"DDM: Mario's samples":"DDM: synthesized",C_GRAY);
    cv_blit(0,0);
    cv_begin(240,120,C_BLACK);cv_rect(6,1,228,1,C_DIM);
    cv_text(6,8,&FONT_XS,"SCENES   PRESET choose   SEL load",amber);
    for(int i=0;i<4;i++){
        int s=(scene_cursor/4)*4+i,y=28+i*20;
        number(s+1,buf);cv_text(10,y,&FONT_S,buf,s==scene_cursor?amber:C_GRAY);
        int used=scene_load(s,&scene_tmp);name_trim(nm,scene_tmp.name);
        cv_text(36,y,&FONT_S,used?nm:"-",s==scene_cursor?C_WHITE:C_GRAY);
    }
    cv_text(6,108,&FONT_XS,"GLO again: cassette master",C_GRAY);
    cv_blit(0,120);
}
