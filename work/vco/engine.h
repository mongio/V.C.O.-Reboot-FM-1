// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <stdint.h>
#include "arranger.h"
enum { MS, SH, DR, SR, ORGAN, MAKER, DOD, SPRING, CS9, PT9, MACHINES };
enum { MAXP=64, LANES=7, STEPS=100 };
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
int factory_count(int bank);
const char *factory_name(int bank,int index);
int factory_apply(int bank,int index);
