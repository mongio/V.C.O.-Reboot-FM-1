# V.C.O. Reboot 0.6 TEST

Identity `FM-1_749000600`. Built with fm1-base and the JieLi toolchain (20260730.1). Not yet played on a physical FM-1.

## Buttons and encoders

| Control | 0.6 |
| --- | --- |
| ALGO | MS-20 → SH-101 → Poly-800 → PR-110R → Bravissimo! → Soundmaker → DR-110 → SR-88 → DDM → multitrack |
| SELECT / EDIT | pages of the instrument |
| PRESET | factory presets, then the user's named presets |
| SAVE short | stores the studio (sounds, patterns, DDM patterns) |
| SAVE held 0.7 s | save page: K1 preset/scene, K2 slot, K3 or SELECT cursor, K4 or PRESET letter, SAVE stores, any other button cancels |
| GLO | SYSTEM (CPU and peak, governor, battery, key backlight on K1, scenes: PRESET chooses, SEL loads); GLO again: cassette master (two pages), then back |
| ENV / LFO | envelope / modulation page (MS-20, SH-101, Poly-800, Soundmaker, PR-110R) |
| ARP | Bravissimo! from the organ and back; SH-101 arpeggio mode |
| SEQ | step editor: DR-110, SR-88, DDM (K4 chooses DDM-110 / DDM-220, lane 10 = accent), SH-101 sequence |
| FX | DOD 680 → Hammond spring → CS9 → PT9 |

MIDI: channel 6 Poly-800, channel 12 DDM (General MIDI drum notes); the other channels as in 0.5.

## Sound

- DOD 680: hiss flat from 150 Hz to about half the BBD clock (2.2 kHz at 451 ms), then 24 dB per octave; left and right uncorrelated; rises with the repeats, wanders at 0.25–0.4 Hz. Measured on track 05 and 08 (the hum left out).
- MS-20: both filters at twice the rate, EG2 at every sample; PEAK self-oscillates from about 70; CHARACTER page: FILTER (EARLY Korg35 / LATE OTA, default LATE as before), DRIVE.
- SH-101: four non-linear stages, 16 Hz–16 kHz, ENV over the whole range, KYBD one octave per octave, self-oscillation from about 85–90; envelopes at every sample with RC curves (attack from 1.5 ms); CHARACTER page: DRIVE. Levels about 7–10 dB higher than 0.5.
- SuperPartner: two new pages (Accompaniment: START, BASS, ADD PERCUSSION, 2nd rhythm; Balance / p–f). Rhythm data are reconstructions, as no Farfisa pattern data are published.
- Hammond spring: two springs of 33.2 and 41.1 ms, decay 0.6 s to about 8 s.
- Poly-800: DCO feet 16'/8'/4'/2' (FEET is a mask: 8 = 16', 4 = 8', 2 = 4', 1 = 2'), DOUBLE, interval, detune, noise, one 24 dB filter for all voices with one six-stage DEG, amp DEG six stages, MG with delay, chorus, HOLD, CHORD MEMORY. Factory: Brass 800, Organ 800, Strings 800.
- DDM-110/220: 18 voices, 32 patterns per machine (8 starting grooves each), LAST STEP, GRIT, SOUNDS (samples / synth). The public build synthesizes the voices; sample sets are not redistributable.

## CPU

A governor follows the processor load: above 88 % the Poly-800 drops to 4 voices and the MS-20/SH-101 filters to the single rate, then to 2 voices; under 70 % it steps back. Released voices fade. On the host, 0.6 with every instrument playing costs about 1.6 times 0.5.

## Storage

The studio is now kept in parts (settings, patterns, DDM, 13 user banks, 3 scene objects in the data area). A 0.5 or 0.3 studio is converted once at the first start; 0.5 scene files open in the 0.6 editor.
