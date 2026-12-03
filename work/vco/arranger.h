// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <stdint.h>
enum { AR_TRACKS=7, AR_PATTERNS=8, AR_STEPS=32, AR_BARS=32, AR_EVENTS=352 };
typedef struct { uint8_t pattern,track,step,note,velocity,duration; } ArrNote;
typedef struct {
    ArrNote notes[AR_EVENTS];
    uint16_t count;
    uint8_t length[AR_PATTERNS], chain[AR_BARS], bars, song, pattern, mute;
} Arrangement;
extern unsigned ar_track, ar_cursor, ar_bar, ar_armed, ar_full;
extern volatile unsigned ar_changed;
int ar_current(void);
int ar_position(void);
void ar_erase(void);
void ar_input(int track,int note,int velocity);
void ar_transport(int play);
void ar_beat(void);
void ar_close_recording(void);
int ar_valid(void);
void ar_defaults(void);
