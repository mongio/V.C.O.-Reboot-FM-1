# Bravissimo! · 0.4 test build

This section combines the PR-110R SuperPartner rhythm accompaniment with its Bravissimo arpeggios and Extra Men registrations. The FM-1 keys play the lower manual while this section is open. The organ and its accompaniment share one engine and the existing lower-manual MIDI channel (5).

## Play it

1. From the PR-110R, turn ALGO one click clockwise or press ARP. In the offline editor choose **Bravissimo!**.
2. On the first page pick a rhythm with **K1**. Raise **K2** for drums, then press **PLAY**. For accompaniment, raise **K3** (bass) and **K4** (chords) and hold a chord on the lower manual.
3. Turn SELECT one click to **Extra Men / spring**. **K1** enables the style's extra players, **K2** sets their level, **K3** sends the Farfisa drums to the spring tank, and **K4** selects independent output or the organ's direct level. Select **Independent** when trying a scene saved by version 0.3. To hear the drums alone through the spring, set the master spring Send to zero, then raise Drum spring.
4. The next three pages provide ON, DUET and LOW for each arpeggio lane. Arp monitor on the last page lets you listen directly. The existing ESP patch uses the arpeggiator output independently. With the factory linked patch active, a lower-manual chord also plays the MS-20. Use SEL on the organ to switch to manual routing when auditioning the accompaniment alone.
5. SAVE stores the settings with the scene. The binary scene layout is compatible with the 0.3 editor.

## Listening example

The FLAC is rendered by the firmware engine. Each example lasts about 3.34 seconds.

| Start | Example |
| --- | --- |
| 0.0 s | Fox Trot drums, dry |
| 3.3 s | Same drums and level, drum spring send at 85% |
| 6.7 s | Fox Trot, minor chord with bass and banjo |
| 10.0 s | Beguine, same chord with piano |
| 13.4 s | Jazz Waltz, same chord with brass |

## Historical basis

The Professional 110 owner's manual identifies 15 rhythm selections and the corresponding Extra Men voices. It also describes the three arpeggio lanes, DUET alternating between the outer notes of the held chord and LOW transposing one octave down. The manual describes three special two-button combinations. This test build supports one rhythm selection at a time. [Owner’s manual, SuperPartner and Bravissimo section](https://www.scribd.com/document/1035384103/owner-s-Professional-110-low)

The style-specific drum patterns, bass and chord rhythms, Extra Men articulation and arpeggio contours are reconstructions. The drum spring send is an FM-1 performance control inspired by the duo’s recording. Hardware comparisons are still needed to verify the individual hits, voicings, tone and timing.

## Verification

The native firmware booted in the emulator. The panel test operates ALGO, ARP, SELECT and PLAY. The audio test checks all 15 styles, bass, chords, Extra Men and the dedicated spring return. Physical FM-1 testing is pending. With the build dependencies extracted, run from the root:

```sh
cc -O2 -DPLAT_HOST -Iwork/base/include -Iwork/vco tests/bravissimo.c -lm -o tests/bravissimo
python3 tests/bravissimo.py
(cd work && python3 base/tools/build.py vco --host)
mkdir -p /tmp/bravissimo-panel
work/vco/build/host/vco-studio_host tests/bravissimo-panel.txt /tmp/bravissimo-panel
```
