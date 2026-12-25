// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <stdint.h>
#include "arranger.h"
// 0.6: the Korg DDM-110/220 and the Korg Poly-800 join the instruments (before the effects, so "m < DOD"
// still means an instrument). Saved 0.5 scenes are moved to the new order when loaded (app.c).
enum { MS, SH, DR, SR, ORGAN, MAKER, DDM, P800, DOD, SPRING, CS9, PT9, MACHINES };
enum { MAXP=80, LANES=7, STEPS=100 };
// 0.6 controls added after the 0.5 pages (their indices stay)
enum { MS_FILTER=64, MS_DRIVE=65, SH_DRIVE=36 };
enum { DOD_SYNC=8, MS_MGSYNC=66, SH_LFOSYNC=37, FX_POSITION=4, FX_SYNC=5 };
float tempo_hz(int sync);
float vco_brav_led(int line);
void vco_fill_new(uint8_t (*val)[MAXP]);
extern const uint8_t pages06[MACHINES];
extern const float sync_beats[9];
// 0.8: BALANCE is the percussion's tone (owner's manual: VOLUME/BALANCE = volume and tone of the percussion group)
enum { SP_START=44, SP_BASS=45, SP_PERC=46, SP_RHYTHM2=47, SP_TONE=48, SP_PF=49, SP_STYLE=50 };
float vco_partner_lamp(void);
int vco_partner_beat(int lane);
void vco_from07(uint8_t (*val)[MAXP]);
void vco_organ07(uint8_t *organ);
typedef struct {
    uint32_t magic;
    uint8_t val[MACHINES][MAXP], kit[2][16][16], melody[STEPS], count;
    uint8_t song[2][128],song_count[2],dr_length[16];
    int8_t octave;
    uint8_t machine;
    Arrangement arr;
} Studio;
typedef struct {const char *label; uint8_t max, initial;} Knob;
typedef struct {const char *label; Knob knob[4];} Page;
extern const Page *const panels[MACHINES];
extern const uint8_t pages[MACHINES];
extern const char *const titles[MACHINES];
extern const char *const lane_name[2][7];
extern Studio studio;
// the DDM-110/220's patterns: two machines x 32 patterns x 16 steps, bits 0-8 the voices, bit 9 the accent
typedef struct {uint32_t magic;uint16_t pattern[2][32][16];} DdmBank;
extern DdmBank ddm;
extern const char *const ddm_voice_name[19];
void ddm_hit(int voice,float vel);
uint16_t ddm_remap06(uint16_t mask,int machine);
extern const int ddm_has_samples;
void p8_note(int note,int on);
void vco_defaults(void);
int vco_valid(void);
int vco_delay_ms(void);
int vco_delay_limit(void);
int vco_frequency(void);
int vco_esp_gate(void);
void vco_init(void);
void vco_bend(int part,int value);
void vco_wheel(int part,int value);
void vco_play(int yes);
int vco_running(void);
int vco_position(int kit);
void vco_note(int m,int note,int vel,int lower);
void vco_pressure(int note,int amount);
void vco_release(int m,int note,int lower);
void vco_hit(int kit,int lane,float strength);
void vco_render(int32_t *lr,unsigned n,unsigned master);
void vco_silence(void);
// 0.6 CPU governor (app.c, from plat_cpu_pct): 0 normal; 1 the Poly-800 at 4 voices and the MS-20/SH-101 filters at
// the single rate; 2 the Poly-800 at 2 voices. Voices over the limit are released (they fade), never cut.
extern volatile int vco_governor;
int factory_count(int bank);
const char *factory_name(int bank,int index);
int factory_apply(int bank,int index);
int factory_scope(int bank,int k);
