# V.C.O. Reboot 0.7 TEST

Identity `FM-1_749000700`. Built from 0.6 with the material Mario sent on 5 December 2026 (recordings of the duo,
photographs, memories of the setup). Not yet played on a physical FM-1.

## Bravissimo (SuperPartner)
- Three lines that play at the same time, each in its own register: III low (root and fifth on the rhythm's bass
  beats), II middle (a turn inside the chord on the chord/Extra Men accents), I high (a running arpeggio up and down
  two octaves: 16ths on Bossa Nova…Shake, 8ths or triplet 8ths on the others). Together: four octaves.
- DUET: the line plays two voices (its note and the next chord tone above: the fourths/fifths heard on the tapes).
  LOW: an octave down. LANE TIMING "together": all lines on line I's rhythm.
- Voice: divider square at 8' + 4' (the strong second harmonic measured on the recordings), softened; held until
  the line's next note, DECAY from plucked to held. Lamps for lines I, II, III on the display.
- Driven by the SuperPartner clock: follows the master tempo and START KEY.
- CHORD STYLE (Balance / p-f page): Full or Accordion (the 21/10/1981 ostinato: bass, then the chord tones from
  the lowest, ~0.09 s apart, reed voice with bellows tremolo).
- Figures remain a reconstruction (no published pattern data).

## Sends and effects chain
- Every instrument has a SEND page: PEDALS (phaser + chorus), DOD, SPRING, PAN. PR-110R: organ, SuperPartner and
  arpeggio have separate DOD sends (pages Send organ, Send partner / arp). All at 100 and pans in the middle =
  exactly the 0.6 mix. Presets leave the sends alone.
- CS9 and PT9: page Position / sync. PRE (before delay and spring, as before) or POST (at the end, on the mix with
  echoes and spring). Saved in the scene.

## Master tempo
Sync (Off, 1/16, 1/8T, 1/8, 1/8., 1/4T, 1/4, 1/4., 1/2) on: DOD 680 time (halved while longer than the circuit
allows), MS-20 MG, SH-101 LFO (and the SH-101 clock in LFO mode), Poly-800 MG, CS9 and PT9 speed. Rhythms,
Bravissimo, SH-101 arpeggio/sequence and DDM already ran on the master tempo.

## DOD 680
- Modification up to 640 ms (MAX TIME 0..100 = 550..640 ms).
- Clock whistle only at the end of its travel: nothing under 600 ms, full at 640 ms (measured: a faint 3.42 kHz
  tone at ~600 ms).
- Hiss with a fixed corner (the same at 451 and ~600 ms in the recordings): flat to 1 kHz, +3 dB at 1.25–1.6 kHz,
  −7 dB at 2.5 kHz, −13 dB at 3.15 kHz.

## Instruments
- SR-88: the missing middle (snare body and snap, kick click, cymbal tick at 1.9 and 3.3 kHz): now as loud as the
  DR-110 in every band.
- DDM-110/220: voices in the machines' pad order; ACCENT first in the step editor. DDM patterns saved by 0.6 are
  converted. Photographs of both machines on the display (the one being edited).
- Poly-800: DEG1 for DCO1 and DEG2 for DCO2 (new pages), OCTAVE low/mid/high per DCO, VCF TRIGGER single/multi,
  MG sync. Photograph on the display.

## Compatibility
0.6 studios, user presets, scenes and editor scene files open in 0.7; controls that did not exist get their initial
values (sends 100, pans centred, sync off). 0.5 and 0.3 studios are still converted.

## Checks
Host tests: 0.6 flash (studio, user preset, scene, DDM patterns) loaded by 0.7; 0.5 studio migration; Bravissimo
test; all factory presets; DOD sync (1/8 at 112 BPM = 267 ms); sends and PRE/POST without errors; default sends
reproduce the 0.6 output (difference −100 dB). Build: image 484280 B (public) / 543916 B (personal), RAM 39792 B,
pool 129104 B. Host CPU with everything playing: about 1.16 × 0.6. Not measured on an FM-1.
