// SPDX-License-Identifier: MPL-2.0
// Four controls per LCD page, in the same order as K1 ... K4.
#define K(s,m,d) {s,m,d}
#define EMPTY {0,0,0}
static const Page ms_pages[]={
 {"VCO 1 / VCO 2",{K("Wave 1",3,1),K("Range 1",3,2),K("Pulse width",100,50),K("Level 1",100,78)}},
 {"VCO 2",{K("Wave 2",3,0),K("Range 2",3,1),K("Fine tune",100,50),K("Level 2",100,50)}},
 {"Filters / late",{K("HP cutoff",100,10),K("HP peak",100,10),K("LP cutoff",100,62),K("LP peak",100,35)}},
 {"EG 2",{K("Attack",100,1),K("Decay",100,25),K("Sustain",100,68),K("Release",100,16)}},
 {"Mod generator",{K("Rate",100,35),K("Shape",100,50),K("MG to HP",100,0),K("MG to LP",100,0)}},
 {"EG to filter",{K("EG2 to HP",100,0),K("EG2 to LP",100,40),K("EG2 hold",100,0),K("Glide",100,0)}},
 {"EG 1 / pitch",{K("Delay",100,0),K("Attack",100,5),K("Release",100,15),K("EG1 pitch",100,0)}},
 {"External signal",{K("Signal level",100,55),K("Low cut",100,8),K("High cut",100,85),K("Threshold",100,12)}},
 {"Patch / ESP",{K("Audio to EXT",100,0),K("Env to LP",100,0),K("Trig to EG",1,1),K("F/V to VCO",1,1)}},
 {"ESP / output",{K("CV adjust",100,50),K("MG to pitch",100,0),K("Ext source",1,0),K("Volume",100,76)}},
 {"ESP / patchbay",{K("Signal in",1,0),K("Env to VCA",100,0),K("Env to HP",100,0),K("F/V target",1,0)}},
 {"Patch cords 1-2",{K("Source 1",12,0),K("Jack 1",6,0),K("Source 2",12,0),K("Jack 2",6,0)}},
 {"Patch cords 3-4",{K("Source 3",12,0),K("Jack 3",6,0),K("Source 4",12,0),K("Jack 4",6,0)}},
 {"Patch amounts",{K("Cord 1",100,100),K("Cord 2",100,100),K("Cord 3",100,100),K("Cord 4",100,100)}},
 {"Performance",{K("Master tune",100,50),K("Wheel pitch",100,0),K("Wheel HP",100,0),K("Wheel LP",100,0)}},
 {"Sample and hold",{K("S/H input",4,0),K("S/H clock",2,0),K("S/H slew",100,0),K("Manual trig",1,0)}},
 {"Character",{K("Filter",1,1),K("Drive",100,0),K("MG sync",8,0),EMPTY}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page sh_pages[]={
 {"Source mixer",{K("Saw",100,82),K("Pulse",100,20),K("Sub",100,45),K("Noise",100,0)}},
 {"VCO / PWM",{K("Range",3,1),K("Sub mode",2,0),K("Pulse width",100,20),K("PWM source",2,0)}},
 {"VCF",{K("Cutoff",100,55),K("Resonance",100,35),K("Env depth",100,55),K("Key follow",100,30)}},
 {"Envelope",{K("Attack",100,0),K("Decay",100,26),K("Sustain",100,54),K("Release",100,13)}},
 {"Modulator",{K("Rate",100,35),K("Wave",3,0),K("LFO to VCO",100,0),K("LFO to VCF",100,0)}},
 {"Play mode",{K("VCA gate",1,0),K("Portamento",100,0),K("Arp mode",3,0),K("Volume",100,74)}},
 {"Sequencer",{K("Seq enable",1,0),K("Clock",2,0),K("Gate length",100,72),K("Transpose",48,24)}},
 {"Bender / mod",{K("Bend VCO",24,2),K("Bend VCF",100,0),K("Lever LFO",100,0),K("Master tune",100,50)}},
 {"Trigger / glide",{K("Env trigger",2,0),K("Porta mode",2,1),K("Transpose L/M/H",2,1),K("Key hold",1,0)}},
 {"Character",{K("Drive",100,15),K("LFO sync",8,0),EMPTY,EMPTY}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page dr_pages[]={
 {"Rhythm",{K("Run part",1,0),K("Bank A/B",1,0),K("Pattern",7,0),K("Volume",100,74)}},
 {"Accent / balance",{K("Accent",100,72),K("Balance",100,50),K("Last step",15,15),K("Tempo BPM",255,67)}},
 {"Song chain",{K("Song mode",1,0),K("Song I / II",1,0),K("Measure",127,0),K("Pattern A/B",15,0)}},
 {"Cassette / master",{K("Tape monitor",1,0),K("Treble loss",100,58),K("Tape hiss",100,35),K("Drive",100,38)}},
 {"Cassette transport",{K("Wow",100,23),K("Flutter",100,14),EMPTY,EMPTY}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page sr_pages[]={
 {"Memory rhythm",{K("Run part",1,0),K("Memory",7,0),K("Variation",5,0),K("Volume",100,78)}},
 {"Voice board",{K("Tone",100,50),EMPTY,EMPTY,EMPTY}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page organ_pages[]={
 {"Upper drawbars I",{K("16 ft",8,7),K("5 1/3 ft",8,1),K("8 ft",8,8),K("4 ft",8,6)}},
 {"Upper drawbars II",{K("2 2/3 ft",8,2),K("2 ft",8,3),K("1 3/5 ft",8,0),K("1 1/3 ft",8,0)}},
 {"Upper / manuals",{K("1 ft",8,1),K("Key split",127,60),K("Perc harmonic",8,3),K("Perc level",100,25)}},
 {"Lower drawbars",{K("8 ft",8,7),K("4 ft",8,6),K("2 2/3 ft",8,3),K("2 ft",8,0)}},
 {"Organ controls",{K("Vibrato",100,10),K("Sustain",100,10),K("Key voice",2,0),K("Volume",100,67)}},
 {"SuperPartner rhythm",{K("Rhythm",15,10),K("Perc level",100,0),K("Bass level",100,0),K("Chord level",100,0)}},
 {"Bravissimo I",{K("On I",1,1),K("Duet I",1,0),K("Low I",1,0),K("Decay",100,48)}},
 {"Bravissimo II",{K("On II",1,1),K("Duet II",1,0),K("Low II",1,0),K("Arp volume",100,84)}},
 {"Bravissimo III",{K("On III",1,1),K("Duet III",1,0),K("Low III",1,0),K("Arp monitor",100,0)}},
 {"Manuals / output",{K("Local keys",2,2),K("Organ direct",100,0),K("Arp octaves",1,0),K("Arp design",1,1)}},
 {"Extra Men / spring",{K("Extra Men",1,0),K("Extra level",100,65),K("Drum spring",100,0),K("Part output",1,1)}},
 {"Accompaniment",{K("Start",3,0),K("Bass",3,1),K("Add percussion",1,1),K("Rhythm + 2nd",15,0)}},
 {"Percussion / Extra",{K("Perc tone",100,50),K("Extra p-f",100,60),K("Chord style",2,0),EMPTY}},
 {"Send organ",{K("Pedals",100,100),K("DOD organ",100,100),K("Spring",100,100),K("Pan",100,50)}},
 {"Send partner / arp",{K("DOD partner",100,100),K("DOD arp",100,100),K("Pedals arp",100,100),K("Pan arp",100,50)}}
};
static const Page maker_pages[]={
 {"Sections",{K("Strings 8 ft",100,66),K("Strings 4 ft",100,36),K("Poly level",100,0),K("Mono level",100,0)}},
 {"Strings",{K("Brilliance",100,65),K("Attack",100,35),K("Sustain",100,35),K("Ensemble",100,100)}},
 {"Poly section",{K("Preset",3,3),K("Brilliance",100,55),K("Decay",100,35),K("Split",1,0)}},
 {"Mono section",{K("Preset / Free",12,12),K("Wave",2,0),K("Cutoff",100,60),K("Resonance",100,20)}},
 {"Mono envelope",{K("Attack",100,4),K("Decay",100,26),K("Sustain",100,70),K("Release",100,20)}},
 {"Expression",{K("Glide",100,0),K("Vibrato",100,10),K("Env to VCF",100,32),K("Volume",100,70)}},
 {"Touch control",{K("Destination",4,0),K("Amount",100,65),EMPTY,EMPTY}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page ddm_pages[]={
 {"DDM-110 Super Drums",{K("Run 110",1,0),K("Pattern",31,0),K("Level",100,78),K("Accent",100,55)}},
 {"DDM-220 Percussion",{K("Run 220",1,0),K("Pattern",31,0),K("Level",100,72),K("Accent",100,55)}},
 {"Voice levels",{K("Toms",100,85),K("Hi-hat",100,80),K("Cymbal",100,75),K("Rim/clap",100,85)}},
 {"Machine",{K("Last step",15,15),K("Grit",100,50),K("Sounds",1,1),K("Keys",1,0)}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page poly_pages[]={
 {"DCO 1",{K("Wave 1",1,0),K("Feet 1",15,12),K("Level 1",31,31),K("Double",1,0)}},
 {"DCO 2",{K("Wave 2",1,1),K("Feet 2",15,6),K("Level 2",31,22),K("Detune",7,3)}},
 {"DCO 2 / mix",{K("Interval",4,0),K("Noise",31,0),K("Chorus",1,1),K("Volume",100,72)}},
 {"VCF",{K("Cutoff",99,42),K("Resonance",15,5),K("Kbd track",2,1),K("EG int",31,18)}},
 {"DEG1 DCO1",{K("Attack",31,0),K("Decay",31,14),K("Break",31,20),K("Slope",31,16)}},
 {"DEG1 DCO1 / keys",{K("Sustain",31,18),K("Release",31,12),K("Hold",1,0),K("Chord mem",1,0)}},
 {"DEG3 VCF",{K("Attack",31,0),K("Decay",31,12),K("Break",31,12),K("Slope",31,18)}},
 {"DEG3 VCF / MG",{K("Sustain",31,6),K("Release",31,12),K("MG freq",31,12),K("MG delay",31,4)}},
 {"Modulation",{K("MG to DCO",15,0),K("MG to VCF",15,0),K("Bend",12,2),EMPTY}},
 {"DEG2 DCO2",{K("Attack",31,0),K("Decay",31,14),K("Break",31,20),K("Slope",31,16)}},
 {"DEG2 DCO2 / octave",{K("Sustain",31,18),K("Release",31,12),K("Octave 1",2,1),K("Octave 2",2,1)}},
 {"Trigger / sync",{K("VCF trigger",1,1),K("MG sync",8,0),EMPTY,EMPTY}},
 {"Send",{K("Pedals",100,100),K("DOD",100,100),K("Spring",100,100),K("Pan",100,50)}}
};
static const Page dod_pages[]={
 {"Analog delay 680",{K("Time ms",100,80),K("Feedback",100,43),K("Local mix",100,26),K("Remote mix",100,26)}},
 {"VCO modification",{K("Circuit",1,1),K("Max time ms",100,50),K("Hiss",100,50),K("Clock bleed",100,36)}},
 {"Tempo sync",{K("Sync",8,0),EMPTY,EMPTY,EMPTY}}
};
static const Page spring_pages[]={{"Hammond spring",{K("Send",100,17),K("Decay",100,53),K("Damping",100,45),K("Dispersion",100,60)}}};
// 0.7: each pedal before (PRE: ahead of delay and spring, as in 0.6) or after (POST: on the stereo mix at the
// end), saved with the scene; speed free or on the master tempo
static const Page cs_pages[]={{"Stereo Chorus",{K("Speed",100,30),K("Width",100,55),K("Pedal on",1,0),EMPTY}},
 {"Position / sync",{K("Position",1,0),K("Sync",8,0),EMPTY,EMPTY}}};
static const Page pt_pages[]={{"Phaser",{K("Speed",100,30),K("Width",100,65),K("Feedback",100,45),K("Pedal on",1,0)}},
 {"Position / sync",{K("Position",1,0),K("Sync",8,0),EMPTY,EMPTY}}};
const Page *const panels[]={ms_pages,sh_pages,dr_pages,sr_pages,organ_pages,maker_pages,ddm_pages,poly_pages,dod_pages,spring_pages,cs_pages,pt_pages};
const uint8_t pages[]={18,11,6,3,15,8,5,13,3,1,2,2};
const char *const titles[]={"MS-20 late","SH-101","Boss DR-110","Sound Master SR-88","Farfisa PR-110R","Farfisa Soundmaker","Korg DDM-110/220","Korg Poly-800","DOD 680","Hammond spring","Ibanez CS9","Ibanez PT9"};
const char *const lane_name[2][7]={{"Kick","Snare","Closed hat","Open hat","Cymbal","Clap","Accent"},{"Kick","Snare","Hi-hat","Cymbal","","",""}};
#undef K
