// SPDX-License-Identifier: MPL-2.0
// 0.6 storage: the 0.5 studio no longer fits one store object (3840 B at most), so it is kept in parts.
//   OBJ_SETTINGS  the sounds now playing (every control), the instrument, the octave, the key light ("VCO6")
//   OBJ_PATTERNS  DR-110/SR-88 kits, SH-101 sequence, song chains, the multitrack arrangement
//   OBJ_DDM       the DDM-110/220 patterns
//   OBJ_USER0..   16 named user presets per instrument or effect (and one bank for the Bravissimo)
//   OBJ_SCENE0..2 8 named scenes: every control of every instrument and effect, tempo and mix included
// A 0.5 (or 0.3) studio found in OBJ_SETTINGS is converted once and kept: nothing of it is lost.
#define SOUND_MAGIC06 0x36434f56u /* "VCO6" */
#define SOUND_MAGIC07 0x37434f56u /* "VCO7": 0.7 */
#define SOUND_MAGIC 0x38434f56u   /* "VCO8" */
#define MAGIC 0x56434f32u         /* the 0.3-0.5 studio (engine.c) */
#define SEQ_MAGIC   0x53434f56u   /* "VCOS" */
#define BANK_MAGIC06 0x42434f56u  /* "VCOB": 0.6 */
#define BANK_MAGIC07 0x37424f56u  /* "VOB7": 0.7 */
#define BANK_MAGIC  0x38424f56u   /* "VOB8" */
#define SCENE_MAGIC06 0x4e434f56u /* "VCON": 0.6 */
#define SCENE_MAGIC07 0x374e4f56u /* "VON7": 0.7 */
#define SCENE_MAGIC 0x384e4f56u   /* "VON8" */
#define DDM_MAGIC06 0x44434f56u   /* "VCOD": 0.6, voices in the 0.6 order */
#define DDM_MAGIC   0x37444456u   /* "VDD7": 0.7, voices in the pad order */
enum { NAME_LEN=10, USER_SLOTS=16, SCENES=8, SCENES_PER_OBJ=3 };
typedef struct { uint32_t magic; uint8_t val[MACHINES][MAXP]; int8_t octave; uint8_t machine, key_light, scene; } SoundState;
typedef struct { uint32_t magic; uint8_t kit[2][16][16], melody[STEPS], count, song[2][128], song_count[2], dr_length[16];
                 Arrangement arr; } SeqState;
typedef struct { uint32_t magic; char name[USER_SLOTS][NAME_LEN]; uint8_t used[USER_SLOTS]; uint8_t val[USER_SLOTS][MAXP]; } UserBank;
typedef struct { char name[NAME_LEN]; uint8_t used; uint8_t val[MACHINES][MAXP]; } Scene;
typedef struct { uint32_t magic; Scene scene[SCENES_PER_OBJ]; } SceneObj;
// the 0.5 studio, as it was saved (ten sections of 64 controls)
typedef struct {
    uint32_t magic;
    uint8_t val[10][64], kit[2][16][16], melody[STEPS], count;
    uint8_t song[2][128],song_count[2],dr_length[16];
    int8_t octave;
    uint8_t machine;
    Arrangement arr;
} Studio05;
static UserBank user_bank[USER_BANKS] PLAT_POOL;   // 19 KB: in the pool, not the scarce RAM
static uint8_t key_light=2, scene_cursor;
static Scene scene_tmp PLAT_POOL;
static int old_machine(int m){return m<DDM?m:m+2;}   // 0.5 order: MS SH DR SR ORGAN MAKER | DOD SPRING CS9 PT9
static void from_05(const Studio05 *o){
    vco_defaults();
    for(int m=0;m<10;m++)for(int p=0;p<64&&p<4*pages[old_machine(m)];p++){
        int nm=old_machine(m);uint8_t v=o->val[m][p];
        if(v<=panels[nm][p/4].knob[p%4].max)studio.val[nm][p]=v;
    }
    __builtin_memcpy(studio.kit,o->kit,sizeof studio.kit);__builtin_memcpy(studio.melody,o->melody,sizeof studio.melody);
    studio.count=o->count;__builtin_memcpy(studio.song,o->song,sizeof studio.song);
    __builtin_memcpy(studio.song_count,o->song_count,sizeof studio.song_count);
    __builtin_memcpy(studio.dr_length,o->dr_length,sizeof studio.dr_length);
    studio.octave=o->octave;studio.machine=(uint8_t)old_machine(o->machine<10?o->machine:ORGAN);studio.arr=o->arr;
}
static int user_obj(int bank){return OBJ_USER0+bank;}
static int bank_machine(int bank){return bank==USER_BANKS-1?ORGAN:bank;}    // the last bank: the Bravissimo's
static int bank_of(int m,int partner){return partner?USER_BANKS-1:m;}
static int save_all(void){
    static SoundState s PLAT_POOL;static SeqState q PLAT_POOL;
    s=(SoundState){.magic=SOUND_MAGIC,.octave=studio.octave,.machine=studio.machine,.key_light=key_light,.scene=scene_cursor};
    __builtin_memcpy(s.val,studio.val,sizeof s.val);
    q=(SeqState){.magic=SEQ_MAGIC,.count=studio.count,.arr=studio.arr};
    __builtin_memcpy(q.kit,studio.kit,sizeof q.kit);__builtin_memcpy(q.melody,studio.melody,sizeof q.melody);
    __builtin_memcpy(q.song,studio.song,sizeof q.song);__builtin_memcpy(q.song_count,studio.song_count,sizeof q.song_count);
    __builtin_memcpy(q.dr_length,studio.dr_length,sizeof q.dr_length);
    ddm.magic=DDM_MAGIC;
    int bad=plat_store_save(OBJ_SETTINGS,&s,sizeof s);
    bad|=plat_store_save(OBJ_PATTERNS,&q,sizeof q);
    if(ddm_dirty||plat_store_size(OBJ_DDM)!=(int)sizeof ddm){bad|=plat_store_save(OBJ_DDM,&ddm,sizeof ddm);if(!bad)ddm_dirty=0;}
    return bad==0;
}
static void load_all(void){
    static union { Studio05 old; SoundState s; uint8_t raw[PLAT_STORE_MAX]; } buf PLAT_POOL;
    static SeqState q PLAT_POOL;
    vco_defaults();
    int len=plat_store_load(OBJ_SETTINGS,buf.raw,sizeof buf.raw),converted=0;
    if(len==(int)sizeof(Studio05)&&buf.old.magic==MAGIC){from_05(&buf.old);converted=1;}
    else if(len==1344&&buf.raw[0]==0x31&&buf.raw[1]==0x4f&&buf.raw[2]==0x43&&buf.raw[3]==0x56){
        // 0.1-0.3: 8 rows of 56 bytes, then the pattern/song payload (as 0.5 read it)
        static Studio05 o PLAT_POOL;const unsigned knobs[]={56,28,20,4,40,28,8,4};
        __builtin_memset(&o,0,sizeof o);o.magic=MAGIC;o.machine=ORGAN;
        for(int m=0;m<10;m++)for(int p=0;p<64&&p<4*pages[old_machine(m)];p++)o.val[m][p]=panels[old_machine(m)][p/4].knob[p%4].initial;
        for(int m=0;m<8;m++)__builtin_memcpy(o.val[m],buf.raw+4+56*m,knobs[m]);
        __builtin_memcpy((uint8_t *)&o+__builtin_offsetof(Studio05,kit),buf.raw+452,889);
        if(o.val[SH][17]==2)o.val[SH][17]=1;else if(o.val[SH][17]==3)o.val[SH][17]=2;
        from_05(&o);converted=1;
    }else if(len==(int)sizeof(SoundState)&&(buf.s.magic==SOUND_MAGIC||buf.s.magic==SOUND_MAGIC07||buf.s.magic==SOUND_MAGIC06)){
        if(buf.s.magic==SOUND_MAGIC06)vco_fill_new(buf.s.val);
        if(buf.s.magic!=SOUND_MAGIC){vco_from07(buf.s.val);converted=1;}
        for(int m=0;m<MACHINES;m++)for(int p=0;p<4*pages[m];p++)
            if(buf.s.val[m][p]<=panels[m][p/4].knob[p%4].max)studio.val[m][p]=buf.s.val[m][p];
        studio.octave=buf.s.octave;studio.machine=buf.s.machine<MACHINES?buf.s.machine:ORGAN;
        key_light=buf.s.key_light<=2?buf.s.key_light:2;scene_cursor=buf.s.scene<SCENES?buf.s.scene:0;
        if(plat_store_load(OBJ_PATTERNS,&q,sizeof q)==(int)sizeof q&&q.magic==SEQ_MAGIC){
            __builtin_memcpy(studio.kit,q.kit,sizeof q.kit);__builtin_memcpy(studio.melody,q.melody,sizeof q.melody);
            studio.count=q.count;__builtin_memcpy(studio.song,q.song,sizeof q.song);
            __builtin_memcpy(studio.song_count,q.song_count,sizeof q.song_count);
            __builtin_memcpy(studio.dr_length,q.dr_length,sizeof q.dr_length);studio.arr=q.arr;
        }
    }
    if(!vco_valid()){
        // keep the sounds even when the patterns are damaged
        static Studio keep PLAT_POOL;keep=studio;vco_defaults();
        __builtin_memcpy(studio.val,keep.val,sizeof studio.val);studio.machine=keep.machine<MACHINES?keep.machine:ORGAN;
        if(!vco_valid())vco_defaults();
    }
    static DdmBank d PLAT_POOL;
    if(plat_store_load(OBJ_DDM,&d,sizeof d)==(int)sizeof d){
        if(d.magic==DDM_MAGIC)ddm=d;
        else if(d.magic==DDM_MAGIC06){
            for(int k=0;k<2;k++)for(int p=0;p<32;p++)for(int i=0;i<16;i++)d.pattern[k][p][i]=ddm_remap06(d.pattern[k][p][i],k);
            d.magic=DDM_MAGIC;ddm=d;ddm_dirty=1;converted=1;
        }
    }
    for(int b=0;b<USER_BANKS;b++){
        if(plat_store_load(user_obj(b),&user_bank[b],sizeof user_bank[b])!=(int)sizeof user_bank[b]||
           (user_bank[b].magic!=BANK_MAGIC&&user_bank[b].magic!=BANK_MAGIC07&&user_bank[b].magic!=BANK_MAGIC06))
            __builtin_memset(&user_bank[b],0,sizeof user_bank[b]);
    }
    if(converted)save_all();       // the 0.5 studio, now in the new parts (once)
}
// ---- user presets ----------------------------------------------------------------------------------------------
static int user_count(int bank){int n=0;for(int i=0;i<USER_SLOTS;i++)n+=user_bank[bank].used[i];return n;}
static int user_slot(int bank,int index){for(int i=0;i<USER_SLOTS;i++)if(user_bank[bank].used[i]&&index--==0)return i;return -1;}
static void user_apply(int bank,int slot){
    int m=bank_machine(bank),fb=bank==USER_BANKS-1?MACHINES:m;
    int top=user_bank[bank].magic==BANK_MAGIC06?4*pages06[m]:4*pages[m];   // a 0.6 preset has nothing beyond
    uint8_t v[MAXP];__builtin_memcpy(v,user_bank[bank].val[slot],MAXP);
    if(m==ORGAN&&user_bank[bank].magic!=BANK_MAGIC)vco_organ07(v);        // a 0.6/0.7 SuperPartner preset
    for(int k=0;k<top;k++)if(factory_scope(fb,k)&&v[k]<=panels[m][k/4].knob[k%4].max)
        studio.val[m][k]=v[k];
}
static int user_store(int bank,int slot,const char *name){
    int m=bank_machine(bank);UserBank *u=&user_bank[bank];
    if(u->magic==BANK_MAGIC06)   // the other slots of a 0.6 bank: give them the new controls' initial values
        for(int i=0;i<USER_SLOTS;i++)for(int p=4*pages06[m];p<4*pages[m];p++)u->val[i][p]=panels[m][p/4].knob[p%4].initial;
    if(u->magic!=BANK_MAGIC&&m==ORGAN)for(int i=0;i<USER_SLOTS;i++)vco_organ07(u->val[i]);
    u->magic=BANK_MAGIC;u->used[slot]=1;__builtin_memcpy(u->name[slot],name,NAME_LEN);
    __builtin_memcpy(u->val[slot],studio.val[m],MAXP);
    return plat_store_save(user_obj(bank),u,sizeof *u)==0;
}
// ---- scenes ------------------------------------------------------------------------------------------------------
static int scene_load(int i,Scene *dst){
    static SceneObj o PLAT_POOL;
    if(plat_store_load(OBJ_SCENE0+i/SCENES_PER_OBJ,&o,sizeof o)!=(int)sizeof o||(o.magic!=SCENE_MAGIC&&o.magic!=SCENE_MAGIC07&&o.magic!=SCENE_MAGIC06))return 0;
    *dst=o.scene[i%SCENES_PER_OBJ];
    if(o.magic==SCENE_MAGIC06)vco_fill_new(dst->val);
    if(o.magic!=SCENE_MAGIC)vco_from07(dst->val);
    return dst->used;
}
static int scene_store(int i,const char *name){
    static SceneObj o PLAT_POOL;
    if(plat_store_load(OBJ_SCENE0+i/SCENES_PER_OBJ,&o,sizeof o)!=(int)sizeof o||(o.magic!=SCENE_MAGIC&&o.magic!=SCENE_MAGIC07&&o.magic!=SCENE_MAGIC06))__builtin_memset(&o,0,sizeof o);
    if(o.magic==SCENE_MAGIC06)for(int j=0;j<SCENES_PER_OBJ;j++)vco_fill_new(o.scene[j].val);
    if(o.magic==SCENE_MAGIC06||o.magic==SCENE_MAGIC07)for(int j=0;j<SCENES_PER_OBJ;j++)vco_from07(o.scene[j].val);
    o.magic=SCENE_MAGIC;Scene *s=&o.scene[i%SCENES_PER_OBJ];
    s->used=1;__builtin_memcpy(s->name,name,NAME_LEN);__builtin_memcpy(s->val,studio.val,sizeof s->val);
    return plat_store_save(OBJ_SCENE0+i/SCENES_PER_OBJ,&o,sizeof o)==0;
}
static int scene_apply(int i){
    if(!scene_load(i,&scene_tmp))return 0;
    for(int m=0;m<MACHINES;m++)for(int p=0;p<4*pages[m];p++)
        if(scene_tmp.val[m][p]<=panels[m][p/4].knob[p%4].max)studio.val[m][p]=scene_tmp.val[m][p];
    return 1;
}
