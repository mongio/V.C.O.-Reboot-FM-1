// SPDX-License-Identifier: MPL-2.0
// cc -O2 -DPLAT_HOST -DDDM_NO_PRIVATE -Iwork/base/include -Iwork/vco tests/partner_meter.c -lm -o /tmp/meter
#include "engine.c"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static int failures;
static void check(int ok, const char *why, int style, int bpm) {
    if (!ok) {
        if (failures < 10) fprintf(stderr, "%s (style %d at %d BPM)\n", why, style, bpm);
        failures++;
    }
}
static void setup(int style, int bpm) {
    vco_silence(); vco_defaults(); vco_init();
    VAL(DR,7)=bpm-45; VAL(ORGAN,20)=style; VAL(ORGAN,SP_START)=START_CONT;
    vco_play(1);
    vco_note(ORGAN,48,100,1); vco_note(ORGAN,52,100,1); vco_note(ORGAN,55,100,1);
}
static void primary(int style,int bpm) {
    setup(style,bpm);
    const PartnerStyle *p=&partner_styles[style];
    const double samples=RATE*60.0/(bpm*p->subdivisions);
    float phrase[24]={0};
    int steps=8*p->steps;
    for(int sample=0;sample<ceil(steps*samples);sample++) {
        unsigned old=brav_slot,bar=partner_bar;
        partner_clock(style);
        int step=(int)lround(sample/samples),pos=step%p->steps;
        if(partner_bar!=bar)
            check(pos==0&&fabs(sample-step*samples)<=1.05,"downbeat timing",style,bpm);
        if(brav_slot!=old) {
            check(fabs(sample-step*samples)<=1.05,"arp timing",style,bpm);
            check((brav_design[style].mask>>pos)&1,"unexpected arp onset",style,bpm);
            float pitch=brav[old&1].inc[0];
            if(step<p->steps)phrase[pos]=pitch;
            else check(phrase[pos]==pitch,"arp pitch moved between bars",style,bpm);
        }
    }
    check(partner_bar==8,"bar count",style,bpm);
    int hits=0;
    for(int pos=0;pos<p->steps;pos++)hits+=(brav_design[style].mask>>pos)&1;
    check(brav_slot==(unsigned)(hits*8),"missing arp onsets",style,bpm);
}
static void secondary(int first,int second,int bpm) {
    setup(first,bpm); VAL(ORGAN,SP_RHYTHM2)=second; VAL(ORGAN,SP_PERC)=1;
    const PartnerStyle *p=&partner_styles[first],*q=&partner_styles[second];
    // Choose a percussion voice and determine the exact union on the quarter-note grid.
    double tick=RATE*60.0/(12*bpm);
    int seen=0;
    for(int sample=0;sample<(int)(144*tick);sample++) {
        pkit.amp[PK_SNARE]=0;
        partner_clock(first);
        int t=(int)lround(sample/tick),dp=12/p->subdivisions,dq=12/q->subdivisions;
        int hit=(!(t%dp)&&((p->snare>>((t/dp)%p->steps))&1))
             || (!(t%dq)&&((q->snare>>((t/dq)%q->steps))&1));
        if(pkit.amp[PK_SNARE])
            check(hit&&fabs(sample-t*tick)<=1.05,"mixed-grid snare off beat",first,bpm);
        // Where rounding permits either adjacent sample, collect both.
        if(pkit.amp[PK_SNARE])seen=1;
        if(sample==(int)floor(t*tick)+1) {
            check(seen==hit,"missing or extra mixed-grid snare",first,bpm);seen=0;
        }
    }
}
// A held triad must use all three columns and the selected register span,
// including sparse up/down designs (Fox Trot has only eight attacks per bar).
static void contour(int style,int five) {
    setup(style,120); partner_keys(); VAL(ORGAN,38)=five;
    const int keys[]={48,52,55};
    int used=0,lo=127,hi=0,previous=-1,falling=0;
    for(int pos=0;pos<partner_styles[style].steps;pos++) {
        unsigned slot=brav_slot; brav_step(style,pos,100);
        if(slot==brav_slot)continue;
        float inc=brav[slot&1].inc[0];
        int note=(int)lround(69+12*log2(inc*RATE/440));
        for(int i=0;i<3;i++)if(note%12==keys[i]%12)used|=1<<i;
        if(note<lo)lo=note;
        if(note>hi)hi=note;
        if(previous>=0&&note<previous)falling=1;
        previous=note;
    }
    check(used==7,"missing Bravissimo column",style,120);
    check(hi/12-lo/12==(five?4:3),"octave span truncated",style,120);
    if(brav_design[style].shape==B_UPDOWN)check(falling,"missing descending phrase",style,120);
}
int main(void) {
    for(int s=1;s<=15;s++){contour(s,0);contour(s,1);}
    const int tempi[]={45,112,137,300};
    for(unsigned b=0;b<sizeof tempi/sizeof tempi[0];b++) {
        for(int s=1;s<=15;s++) primary(s,tempi[b]);
        secondary(10,9,tempi[b]); secondary(9,10,tempi[b]); secondary(14,11,tempi[b]);
    }
    printf("Meter checks: %d failures\n",failures);
    return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
