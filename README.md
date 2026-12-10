# V.C.O. Reboot

V.C.O. Reboot recreates the electronic duo V.C.O.’s live setup on the M-VAVE FM-1. Two monosynths, two drum machines and two Farfisa keyboards share a sequencer and effects. In the duo’s signature patch, the Farfisa Bravissimo arpeggiator drives the MS-20 through its external signal processor. It's still under test, as I still can't find the way to replicate the Superpartner (Bravissimo) accompaniment section in a faithful manner.

## 0.8.1 TEST · Bravissimo timing

[Offline editor and installer](dist/VCO_Reboot_FM1_0_8_1_Editor.html) · [FM-1 firmware](dist/VCO_Reboot_FM1_0_8_1_TEST.fwsc) · [Fox Trot A/B](dist/Bravissimo_FoxTrot_08_081.mp3)

The arpeggio repeats its note and rest pattern from each downbeat. Mixed straight and triplet rhythms share the same quarter note. In Accordion mode the lowest key sounds on the chord trigger, and the remaining keys enter within one subdivision at the current tempo.

The listening example plays four bars of Fox Trot at 120 BPM with the same held C major triad, percussion, bass and Bravissimo I. Version 0.8 starts at 0:00 and 0.8.1 at 0:08.5. Both halves were rendered by the corresponding public firmware engines with identical settings.

The rhythm arrangements are reconstructions. The [Professional 110 manual](https://www.scribd.com/document/1035384103/owner-s-Professional-110-low) describes the 15 different arpeggio designs. Compare the sound with the [PR-110R SuperPartner demonstration](https://www.youtube.com/watch?v=BhvpK-dLMbs) and [Fox Trot demonstration](https://www.youtube.com/watch?v=jibjVEdbBGs).

## 0.8 TEST · the SuperPartner from Farfisa's own documents

[Editor with installer](dist/VCO_Reboot_FM1_0_8_Editor.html) · [FM-1 firmware](dist/VCO_Reboot_FM1_0_8_TEST.fwsc) · [Changes](RELEASE-0.8.md)

- **ADD PERCUSSION** switches the SuperPartner's own percussion group (drum, snare, cymbal, bongo, cow bell, claves), with voices after the Partner 14S rhythm board.
- **START** with four modes, including **Hold**: the chord keeps playing after the keys are let go.
- **Bravissimo** rebuilt after Farfisa's patent US 3,832,479: lowest, second and highest key, four octaves, LOW per column, DUET bouncing the extreme notes.
- Bass on the chord's lowest and highest keys; **Wha Wha Guitar** with a sweeping band-pass; two rhythms together add both rhythms' Extra Men; ON lamp; arp monitor raised with SEL.

## 0.7 TEST · three-line Bravissimo, sends, master-tempo sync

[Editor with installer](dist/VCO_Reboot_FM1_0_7_Editor.html) · [FM-1 firmware](dist/VCO_Reboot_FM1_0_7_TEST.fwsc) · [Changes](RELEASE-0.7.md)

- **Bravissimo** rebuilt: three simultaneous lines in three registers, DUET in two voices, LOW, an 8'+4' divider voice, line lamps; accordion accompaniment.
- **Sends** on every instrument (pedals, DOD, spring, pan); chorus and phaser **before or after** the delay, per scene.
- **Master tempo sync** for the DOD time and every LFO/MG and pedal speed.
- DOD up to 640 ms with the clock whistle only at the end; measured hiss; louder SR-88; DDM in pad order; Poly-800 with two DEGs and DCO octaves; photographs of the DDM and Poly-800.

## 0.6 TEST · new instruments, stronger monosynths, presets with names

[Editor with installer](dist/VCO_Reboot_FM1_0_6_Editor.html) · [FM-1 firmware](dist/VCO_Reboot_FM1_0_6_TEST.fwsc) · [Changes and controls](RELEASE-0.6.md)

- **Korg DDM-110 / DDM-220** in one engine (8-bit, 16 kHz; synthesized voices in the public build) and the **Korg Poly-800** (8 voices, one shared filter, six-stage envelopes, chorus, chord memory).
- **MS-20** (EARLY Korg35 or LATE OTA filter, self-oscillation, drive) and **SH-101** (IR3109-style filter over 10 octaves, envelopes at audio rate) rebuilt.
- **SuperPartner / Bravissimo** as on the real panel: START KEY / CONTINUOUS, BASS / BASS GUITAR, CHORDS, ADD PERCUSSION, two rhythm tabs together, BALANCE and the Extra Men's p–f; the 15 rhythms re-transcribed.
- **DOD 680**: the "crowd" noise is gone; the hiss now follows measurements of the duo's own recordings. **Hammond** two-spring tank.
- **Named user presets** (16 per instrument) and **8 named scenes**; a SYSTEM page (CPU, battery, key backlight); 0.5 studios and scene files open in 0.6.

## Factory presets · 0.5 TEST

The editor and FM-1 now share 21 named presets. Use the PRESET encoder on the instrument or the preset selector in the editor.

[Preset guide](PRESETS.md) · [Editor with installer](dist/VCO_Reboot_FM1_0_5_Editor.html) · [FM-1 firmware](dist/VCO_Reboot_FM1_0_5_TEST.fwsc) · [Listening demo](dist/VCO_05_Preset_Demo.wav)

## Bravissimo · 0.4 TEST

A dedicated Farfisa accompaniment panel with 15 reconstructed rhythm parts, automatic bass and chords, style-specific Extra Men voices and a drum-only spring send. Tested in the emulator and offline editor. Physical FM-1 testing is pending.

[Editor with installer](dist/VCO_Reboot_FM1_0_4_Editor.html) · [Firmware](dist/VCO_Reboot_FM1_0_4_TEST.fwsc) · [Listening demo](dist/Bravissimo_0_4.flac) · [Controls and historical references](BRAVISSIMO.md) · [FM-1 display](dist/bravissimo.png)

## Try version 0.3 TEST

[Download the standalone editor](https://raw.githubusercontent.com/mongio/V.C.O.-Reboot-FM-1/main/dist/VCO_Studio_FM1_0_3_Editor.html) · [Download the FM-1 firmware](https://raw.githubusercontent.com/mongio/V.C.O.-Reboot-FM-1/main/dist/VCO_Studio_FM1_0_3_TEST.fwsc) · [Listen to the delay demo](https://raw.githubusercontent.com/mongio/V.C.O.-Reboot-FM-1/main/dist/DOD_680_Reticon_03_Ascolto.wav)

The editor and firmware still display **VCO Studio 0.3**, the name used when these files were built. The native firmware has booted in the emulator. Audio and installer checks have run in software. Installation and playback on a physical FM-1 still need confirmation.

1. Save the editor link as an `.html` file and open it locally in a desktop browser. The synth, pictures and firmware installer are embedded.
2. Click **Attiva audio**. Select the MS-20 or Farfisa PR-110R, set **Cablaggio** to **Manuale**, then click **Prova suono** or play the on-screen keys. On the FM-1, **SEL** switches between manual playing and the linked patch when either instrument is selected.
3. To hear the linked patch, choose **Bravissimo → MS-20**, select the Farfisa PR-110R, start the transport and hold a chord on the lower manual. Listen for the MS-20 following the arpeggio.

### Install on the FM-1

Back up the FM-1 with [M-Flasher](https://github.com/jvitkauskas/m-flasher) first. Open the downloaded editor in desktop Chrome or Edge, connect the FM-1 with a USB data cable, choose **Installa su FM-1**, then **Install**. Allow MIDI SysEx access and follow the installer prompts until **Done**. The installer contains the same `.fwsc` as the separate download. [SHA-256 checksums](dist/SHA256SUMS)

## Instruments and effects

| Section | Models |
| --- | --- |
| Monosynths | Korg MS-20 (early or late filter), Roland SH-101 |
| Polysynth | Korg Poly-800 |
| Drum machines | Boss DR-110, Sound Master SR-88, Korg DDM-110 / DDM-220 |
| Keyboards | Farfisa Professional PR-110R with Bravissimo, Farfisa Soundmaker |
| Effects | DOD 680 analog delay, Hammond two-spring reverb, Ibanez CS9 stereo chorus and PT9 phaser |

The modified DOD 680 models a Reticon bucket-brigade delay. Past about 300 ms, the repeats darken, the clock whistle drops into the audible range and a diffuse, crowd-like noise rises underneath. The modified upper limit is adjustable from 550 to 600 ms. High feedback pushes the repeats into saturated self-oscillation. The demo plays the same material at **247, 451, 600 and 579 ms** in that order, with feedback raised for the final passage. It was rendered with the firmware engine.

![Instrument photographs and controls on the emulated FM-1 display](dist/VCO_Studio_03_Display_FM1.png)

## Source and verification

- [Firmware source](work/vco) and [editor source](editor)
- [Build instructions](BUILD.md) and [delay measurements](tests/dsp.log)
- [Photo and illustration credits](CREDITS.md) and [firmware source license](work/vco/LICENSE)
