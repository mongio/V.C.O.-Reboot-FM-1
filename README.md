# V.C.O. Reboot

V.C.O. Reboot recreates the electronic duo V.C.O.’s live setup on the M-VAVE FM-1. Two monosynths, two drum machines and two Farfisa keyboards share a sequencer and effects. In the duo’s signature patch, the Farfisa Bravissimo arpeggiator drives the MS-20 through its external signal processor.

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
| Monosynths | Korg MS-20 (late revision), Roland SH-101 |
| Drum machines | Boss DR-110, Sound Master SR-88 |
| Keyboards | Farfisa Professional PR-110R with Bravissimo, Farfisa Soundmaker |
| Effects | DOD 680 analog delay, spring reverb, Ibanez CS9 stereo chorus and PT9 phaser |

The modified DOD 680 models a Reticon bucket-brigade delay. Past about 300 ms, the repeats darken, the clock whistle drops into the audible range and a diffuse, crowd-like noise rises underneath. The modified upper limit is adjustable from 550 to 600 ms. High feedback pushes the repeats into saturated self-oscillation. The demo plays the same material at **247, 451, 600 and 579 ms** in that order, with feedback raised for the final passage. It was rendered with the firmware engine.

![Instrument photographs and controls on the emulated FM-1 display](dist/VCO_Studio_03_Display_FM1.png)

## Source and verification

- [Firmware source](work/vco) and [editor source](editor)
- [Build instructions](BUILD.md) and [delay measurements](tests/dsp.log)
- [Photo and illustration credits](CREDITS.md) and [firmware source license](work/vco/LICENSE)
