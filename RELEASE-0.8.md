# V.C.O. Reboot 0.8 TEST

Identity `FM-1_749000800`. Built from 0.7 with the Farfisa material Mario found in December 2026: the
Professional 110 owner's manual (SuperPartner, Bravissimo and Extra Men pages), the service manuals of the
250 RSE (Partner 14S/14SM rhythm board), VIP 202 and Matador R, and Farfisa's patent US 3,832,479
(L. Aliprandi, 1972) on automatic accompaniment. Not yet played on a physical FM-1.

## SuperPartner, as the owner's manual describes it
- **ADD PERCUSSION** now switches the **percussion group** on and off: bass drum, snare, cymbal, **bongo, cow bell,
  claves**. Without it only the accompaniment, the Bravissimo and the Extra Men play. In 0.6/0.7 the drums always
  played and ADD PERCUSSION only made the chords percussive (that is now Chord style "Percussive").
- **Own percussion voices** after the Partner 14S board: drum 55 Hz, bongo 250 Hz, claves (bridged-T
  oscillators struck by a pulse), snare and cymbal from noise in resonators (short or long cymbal), cow bell from
  two detuned squares, accent on the first beat. Bongo, cow bell and claves added to the Latin rhythms. The
  SuperPartner no longer borrows the DR-110 voices. Overall level matched to 0.7.
- **START** with the four modes of the KEY and CONTINUOUS tabs: *Continuous* (the percussion runs on its own),
  *Key + cont* (starts on the first key, also on the upbeat, and runs on: the 0.7 "Key"), *Key* (starts on the
  beat, stops when the chord is let go), ***Hold*** (starts on the first key and **repeats the chord after it is
  let go**: accompaniment, bass, Bravissimo and Extra Men go on; a new chord replaces it).
- Page **Percussion / Extra**: *Perc tone* (the panel's BALANCE: tone of the percussion group, dark to bright),
  *Extra p-f* (the Extra Men's **volume**, as on the panel), *Chord style* Full / Accordion / Percussive.
  *Perc level* (page 1) is the percussion volume.
- **Two rhythms together** add the Extra Men of both ("special performances": Tango + Beguine = Tango with piano,
  Jazz Waltz + Slow Rock = Jazz Waltz with trombone and piano, Fox Trot + Afro = Fox Trot with banjo and trombone).
- **Bass**: alternates the **lowest and the highest key** of the chord (patent), not root and fifth (a single key
  still alternates with its fifth). Chords: a short rise and tail like the Partner's chord modulator.
- **Wha Wha Guitar** (Extra Men on Bossa Nova, Cha Cha, Shake, Rhythm & Blues, March): a plucked string through a
  band-pass that sweeps open on each stroke, like the VIP 202's automatic wha-wha.
- Yellow **ON** lamp on the display: lights on the first beat of every bar.

## Bravissimo, as the patent builds it
- Three note pickers on the chord: **f1 the lowest key, f2 the second, f3 the highest**. The ON tabs of columns
  I, II, III let them through.
- At each step the rhythm's design picks **which note and which octave** (as played or 1, 2, 3 octaves down:
  **four octaves**; *Arp octaves* on page Manuals / output: 4 or 5). 15 designs, up, down or up and down, with
  rhythmic pauses. A column whose ON is off leaves a rest: two ONs give an arpeggio of two notes.
- **LOW**: that column one octave down. **DUET**: that note leaves the arpeggio and bounces instead (the lowest
  and highest DUET notes alternate; one DUET note bounces between two octaves) on eighths, **the same in every
  rhythm**. Example from the manual: three ON and one DUET = a duet plus an arpeggio of two notes.
- Voice unchanged (divider squares 8' + 4'). It plays without percussion or accompaniment too: every rhythm then
  is a different "prelude".
- **Arp monitor**: SEL "Manual play" now raises it to 80 (SEL "Bravissimo > ESP" sets it back to 0), and the
  arpeggio is 9 dB louder in the mix, as loud as the accompaniment chords. The level going into the ESP is unchanged.

## Compatibility
0.7 and 0.6 studios, user presets, scenes and editor scene files open in 0.8: ADD PERCUSSION is turned on (those
versions always played the drums), a former ADD PERCUSSION becomes Chord style "Percussive", START "Key" stays
the same behaviour (*Key + cont*). The former BALANCE (bass against chords) is now the percussion tone; bass and
chords keep their own levels.

## Checks
Host tests: every rhythm with ADD PERCUSSION on and off (off: silent percussion); the four START modes (Key stops
with the chord, Hold keeps it); Bravissimo notes on C–E–G (C2 to G5, four octaves), DUET alternating C and G with
the arpeggio on E; Wha Wha Guitar; a 0.7 flash (ADD PERCUSSION on, START Key) loaded by 0.8 shows Key + cont,
ADD PERCUSSION On, Chord style Percussive; a 0.7 editor scene opens in the 0.8 editor; the old host scripts
(Bravissimo panel, factory presets) pass. Percussion loudness per rhythm within ±1 dB of 0.7. Build: image
486212 B (public) / 545976 B (personal), RAM 40000 B, pool 129104 B. Host CPU with the SuperPartner playing
everything: about 1.12 × 0.7. Not measured on an FM-1.

## Still reconstructions
The SuperPartner's rhythm patterns and arpeggio designs: Farfisa never published them (custom SGS rhythm ROM).
Frequencies of claves and cow bell, the wha-wha range and the cymbal resonance are estimates.
