# Spike: a WIND engine (sax, clarinet, flute) from STK's physical models

Written 2026-12-02 against 0.8.0 (`a22/main`, 4400541). Nothing here is in A22. The prototype, its harness, its
checks and the listening files are in `local/wind-spike/`, which git ignores. Everything below was run on this Mac;
nothing was run on an FM-1, and nobody has listened to the files yet. Pitch and register were read by
autocorrelation, not by ear.

## Status (2026-12-03: ported, branch `wind-engine`)

The owner chose the lineup ALTO, TENOR, SOPRANO, CLARI, BASS-CL, OBOE, FLUTE, PAN (room for the sax from the start) and
poly with a slur on a reused voice. In the engine a new key takes a free voice, so two overlapping keys play two bores
and nothing slurs; a bore is kept only on a voice stolen while it sounds. Mono legato (MONO's) is what would slur; the
owner kept poly (2026-12-03), so chords and pads play whole. WIND is engine 15 (`core/inst_wind.c`), in WIRE's rows (`wire_rows`), with:

- a 29-point tuning table per algorithm (`tools/wind_tune.c`);
- each algorithm's range, a note past it played an octave in (the flute's stable low end is B3, its table ends at C7;
  ALTO D♭3 to E♭5, TENOR F2 to D5, SOPRANO E3 to F#5: above, this sax model only overblows);
- the breath kept in each model's band: the flute between 0.92 and 1.37, the clarinet between 0.60 and 0.78, the sax
  just over its onset (which follows the reed, not the pitch: 0.77 stiff to 0.45 soft), in a band that moves from
  semitone to semitone and that each sax carries a table of (`tools/wind_sax.c`, fitted after the tuning: the bands
  are narrow enough that a fraction of a cent moves them); REED over a narrow window on the saxes (0.45 to 0.55);
- the saxes' vibrato on the pitch, a fifth of a semitone at VIBRATO 100 (on the breath it pushed them out of their
  band), added after the note is folded into the range (else its dips at the range's bottom flipped an octave);
- REED over each algorithm's window, and a sixth of STK's turbulence inside the reeds' bores (more tips the clarinet
  into its twelfth from A4 to C#5; the breath heard is the air layer outside the bore).

All eight algorithms pass `tests/wind.c`: in tune and in their own register on every key from F2 to G6, at velocities
1 to 127, each knob's ends, VIBRATO at 100 and bent a third of a semitone either way. Off the fitted settings (300 random
knob and velocity settings an algorithm, and small bends), CLARI to PAN hold every one; the saxes slip an octave on 4,
5 and 9 of 300 random settings (ALTO, TENOR, SOPRANO) and ALTO on 3 of 354 small bends. Their bands are narrow (a few
percent of pressure, a single point at four semitones). Also for ears: the saxes' breath heard was raised (2 to 3
times the reeds') so that BREATH is audible on them.

## Why

A22 covers plucked and struck instruments well and blown ones badly. The only sax is CYCLE's REED bank, single cycles
of an alto sax from AKWF. A single cycle keeps the tone colour and loses what makes a sax a sax: breath noise, a
tongued attack, brightness that grows with the breath, a vibrato that comes in after the note starts, and the slur
between two notes. 0.8.0 took CYCLE's KEYS bank out for the same reason (single cycles keep neither a piano's attack
nor its decay). A physical model has these by construction: it simulates the instrument instead of replaying one
moment of it.

## Recommendation

- **Clarinet is ready to port.** It sounds at every velocity and knob position scanned, in its own register, within
  0.2 cents from F1 to C6.
- **Flute and sax work, with known limits.** Both are within a cent of pitch once calibrated, but they jump register:
  the flute to a twelfth on some soft notes from F#3 to B3, the sax an octave up from about G4 at soft and medium
  velocities. No single knob setting keeps a whole sax phrase in its register, so a port needs a per-pitch pressure
  table (below), and the effort goes into that.
- **Leave STK's Brass out.** It was not made to sound below about D5 in any setting scanned.
- **Cost:** on the host the models are the cheapest engines A22 would have (2.8 to 3.6 ms a second of audio for
  eight voices, against FM-4 KEYS' 10.7). By reading the code they need no new RAM if they borrow WIRE's delay rows.
  The code is about 4.5 KB on this Mac before a picture; 0.8.0 has 18.4 KB of flash free.
- **Listening decides it.** Compare `wind_sax.wav` with `cycle_reed_sax_phrase.wav`, the same phrase on CYCLE REED at
  its home knobs, levels matched, before any port starts.

## Sources and licences

| Source | Licence | Used for |
|---|---|---|
| [STK](https://github.com/thestk/stk), Perry R. Cook and Gary P. Scavone, `src/Saxofony.cpp`, `Clarinet.cpp`, `Flute.cpp`, `Brass.cpp` and the headers' `tick()` | MIT, with a non-binding request to send changes back ([LICENSE](https://github.com/thestk/stk/blob/master/LICENSE), [SPDX: MIT-STK](https://spdx.org/licenses/MIT-STK.html)) | The four models, ported line for line |
| [Mutable Instruments Elements](https://github.com/pichenettes/eurorack), Emilie Gillet, `elements/dsp/exciter.cc` (`ProcessFlow`), `tube.cc` | MIT (each file carries the notice; the repository's README gives MIT for the STM32 projects) | Read for reference: its FLOW exciter is a cheap breath turbulence (a random sign flip mixed with noise). Not in the prototype |

A22 is MIT, so the ported files keep STK's copyright notice and licence text, as the Plaits spike planned for Plaits.

**Patents.** Each STK wind header says the model is "possibly subject to patents held by Stanford University, Yamaha,
and others". Those are the digital waveguide patents of the late 1980s and 1990s. A US patent runs 20 years from its
filing, so they should have lapsed. Checked 2026-12-03 (not legal advice): Stanford's waveguide patents with Julius O.
Smith as inventor were filed and granted in the 1980s and 1990s (the latest found, US 5,587,548, granted December 1996);
the Canadian ones, CA 1316260 and CA 2200447, are listed as expired. Any US patent filed before 2006 has run its 20
years by now, and STK's wind models date from the 1990s.

## The prototype

`local/wind-spike/inst_wind.c` is an A22 `InstDef` in A22's C99 (A22's `f32`, `tsin`, `mtof`, `noise_s`, `exp2fx`;
no libm). It builds with 0.8.0's core headers.

- **The models** are STK's `tick()` functions, unchanged in their maths: a reed table and a one-zero loss filter for
  SAX (two delay lines, blown at 0.2 of the bore) and CLARI (one line); a jet table, a one-pole loss filter and a DC
  blocker for FLUTE (a bore and a jet line); a lip resonance and a DC blocker for BRASS.
- **Memory:** each voice keeps its lines in one `int16_t` row of 2,048 samples, scaled so ±8 is full scale, the size
  and type of WIRE's rows. Two-line models split the row into two rings of 1,024. A note too low for its ring plays
  an octave up, as Elements' tube does: the flute's F1 to B1.
- **Added to STK:** high-passed breath noise riding on the breath ("air"); a delayed vibrato that fades in from a
  quarter second, on the pressure and a little on the pitch; a tone low-pass; a rational `atan` for the flute filter's
  phase delay (no libm on the FM-1); and a 12-point tuning table per model (below).
- **Knobs:** K1 BREATH (pressure, turbulence and air), K2 REED (reed stiffness; FLUTE: a puff of air at the start),
  K3 VIBRATO (the delayed vibrato's depth), K4 TONE.
- **Not in it:** a picture (`draw` is empty), use of the mod envelope or the LFO, legato priority, the per-pitch
  pressure table, and the clears a port needs (below).

`harness.c` drives A22 0.8.0's own engines and the prototype through `block`, `note` and `render` with eight voices,
checks the tuning and writes the listening files, dry and through A22's own PLATE (`fx_send_block`). `check.c` scans
pitch and register across knobs and velocities, and brass at low pressure; `check2.c` maps the sax's pressure against
its reed. `ref.cpp` renders STK's original C++ classes for comparison. The harness runs clean under
`-fsanitize=address,undefined`.

## Measured on this Mac

### CPU

Host milliseconds per second of audio, an eight-note chord held, engine level only (no mixing, effect or screen),
the best of five runs. The FM-1 is much slower; read these against each other.

| Engine | ms | Engine | ms |
|---|---|---|---|
| FM-4 BELL | 11.5 | PERC GAMELAN | 6.0 |
| ANALOG SUPER | 11.2 | STACK CLOUD | 5.3 |
| FM-4 KEYS | 10.7 | ELECTRIC RHODES | 4.0 |
| HAZE AETHER | 10.5 | CYCLE REED | 4.0 |
| WIRE BOWED | 8.9 | WAVE HARMON | 4.0 |
| SHAPER CZ-SAW | 7.6 | **WIND FLUTE** | **3.6** |
| WIRE NYLON | 7.1 | **WIND SAX** | **3.3** |
| | | **WIND BRASS** | **2.9** |
| | | **WIND CLARI** | **2.8** |

A waveguide does little a sample: two interpolated reads, a filter, a clamp, a write. The FM-1 still has to say what
it costs there (`tools/fm1_profile.py`), as for every engine.

### Tuning

Cents from the note, a note held at velocity 100 with the default knobs, read over half a second.

| Model | STK's own C++ | The port, as STK | The port, fixed |
|---|---|---|---|
| SAX | flat, −2 at F1 to −42 at C6 | the same to a cent | within 0.1 |
| CLARI | within 0.2 | within 0.1 | within 0.1 |
| FLUTE | −42 to +33, irregular | +3 to +23 | within 0.7 |
| BRASS | silent below about D5 | silent below about D5 | not fixed |

The port reproduces STK, errors included, which says the port is faithful. The fixes:

- **SAX** reads its second line one sample late (STK does too). Reading it at `d` instead of `d + 1` leaves under
  3 cents, and the table the rest.
- **FLUTE**'s pitch depends on the jet as well as the bore, which STK's formula leaves out ("the tuning is still not
  perfect", its source says). A 12-point table does the rest.

The tables, cents each model's delay is lengthened by at MIDI 29, 34 … 84, interpolated between (fitted by the
harness; in `inst_wind.c`):

| Model | 29 | 34 | 39 | 44 | 49 | 54 | 59 | 64 | 69 | 74 | 79 | 84 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| SAX | 0 | 0 | −0.1 | 0 | −0.2 | −0.1 | +0.2 | −0.7 | +0.2 | −1.2 | −1.4 | −2.7 |
| CLARI | 0 | 0 | 0 | 0 | 0 | 0 | −0.1 | 0 | 0 | +0.1 | 0 | 0 |
| FLUTE | +2.7 | +1.9 | +5.4 | +5.5 | +6.4 | +16.3 | +13.3 | +13.2 | +14.8 | +16.6 | +19.3 | +22.9 |

### Register, across knobs and velocity

The pitch check looks for a period near the note's, so a note sounding an octave or a twelfth up still reads as in
tune. `check.c` also compares the period with a half and a third of it, and calls a note **8va** or **12th** when
those correlate as strongly. It scanned the final mapping, F1 to C6 every five semitones, at velocities 1, 40 and
127 with the default knobs, and at velocity 40 with BREATH and REED at each end:

| Model | Sounds | In its own register |
|---|---|---|
| CLARI | everywhere | everywhere, except REED at 1: quiet (rms 0.04) and up a twelfth or an octave from G#2 |
| FLUTE | everywhere | all but F1 and A#1 (an octave up by design, see Memory), F#3 and B3 at a twelfth at velocity 40, and G#2 too with BREATH at 1 |
| SAX | everywhere but REED 0 at velocity 40 (silent across the range) | to about G4; above it an octave up at velocities 1 and 40, and on some notes at 127 |

Tuning in register stays within about 3 cents for SAX and CLARI and 5 for FLUTE across all of these.

### The sax's playable band

`check2.c` set the sax's pressure directly (0.45 to 1.2) against REED (0 to 1) at velocity 40, from B3 to C6. Only
a diagonal band of pressure against reed stiffness plays the note itself. Too little sounds nothing; too much jumps
an octave or a twelfth. The band moves with pitch: no single setting holds every note of a phrase. For the eight notes
of the listening phrase (C4 to D5), the best of twelve knob settings at velocity 100 still left one note (D5) a
twelfth up. That is how a real sax behaves (a player adjusts the embouchure note by note), and it is what a port must
do for the player: **a per-pitch table of pressure (or reed stiffness)** centring each note in its band, with
velocity moving the pressure only within the band. It can be fitted the way the tuning tables were.

### The knobs' playable range

The first scan, at velocity 100, found where STK's controls go past what the models can play, and the prototype maps
the knobs onto those windows: REED onto 0.3 to 0.7 of STK's range for SAX and 0.2 to 0.8 for CLARI, BREATH onto 0 to
0.9 of the flute's pressure. The flute's jet length is fixed at 0.33: each tenth of its range moves the pitch about
20 cents, and the ends 2 to 4 semitones, so it cannot be a knob. Together with the register scan: CLARI's REED window
should stop before its top, and SAX's REED and BREATH need the per-pitch table more than a narrower window.

### Brass does not work as STK has it

STK's Brass sounds only from about D5 up on a plain note-on, in STK's own C++ and in the port. Scans of lip tension
(0.5 to 2 times the note) against pressure, upward from 0.6 to 4.5 and downward from 0.3 to 0.005 (the lip filter is
not normalised, so its gain grows as the note falls), at C2, C3, C4 and C5: nothing sounded at C2 or C3; at C4 only
with the lips 1.2 to 2 times the note, very quietly, and off the note's pitch or an octave up; at C5 the pitch followed the lips,
up to 4 semitones away. A setting that plays was not found in the range scanned. Brass needs a better lip model, or a
different method; A22's FM-4 BRASS and ANALOG BRASS stay its brass for now.

### Size

On this Mac (arm64, `-Os`), the prototype's code and constants come to 4,526 bytes, against 7,829 for WIRE and 4,702
for CHIP (each with its picture). The FM-1's compiler and ISA differ, so the device number comes from CI's image line.
With a picture and the tables, about 6 to 9 KB is the estimate.

## Fitting it into A22

- **The slot.** Engine 15 (`NINST` 14 to 15). `NSLOT` is already 16, so the state needs no new version. A saved tape
  names engines by number, so it goes at the end; `PART` reaches 120, under 255. The planned multi-model engine
  ([PLAN-expansion-sprints](PLAN-expansion-sprints.md)) would take slot 16.
- **RAM: borrow WIRE's rows.** `ks_buf[NVOICE][2048]` (`core/inst_wire.c`, 32 KB in the pool) is the only user of
  that memory, and it is indexed by the voice, not the engine. A voice plays one engine at a time, and
  `core/synth.c` zeroes a voice whose engine changes, so the next engine's note sees `env` 0 and clears what it will
  read. WIRE already does. WIND would read the same rows, with `ks_buf` moved where both engines can reach it. The two
  cores render whole voices, so they never share a row. This is from reading the code; nothing was built for the
  device. SRAM has 664 B spare past the reserve in 0.8.0, so this is the only way it fits.
- **Clear when the model changes, not only the engine.** `synth.c` zeroes a voice only when its engine changes. A voice
  still sounding that goes from a two-ring model (SAX, FLUTE) to a one-ring one (CLARI) within WIND keeps its row and
  its `s[]`, and would read the other model's samples as its own. WIND's note must clear on a change of model as well
  as on a fresh voice, and keep the row only for a slur within one model.
- **Clear only the reach.** The prototype clears the whole row on a fresh note. 0.6.0's J2 found that cost on WIRE's
  chords and cleared only what a note can read. WIND must do the same: the lines' length at the lowest pitch a glide,
  the LFO and the tape's speed can reach, plus a margin.
- **Flash:** about 6 to 9 KB of 18.4 KB.
- **CPU:** expected to sit with the cheapest engines. To measure: the chords table and the jam (`fm1_profile.py`).
- **The amp ENV.** The breath shapes the note itself, so WIND's default ENV is attack 0, full sustain, a short
  release; the ENV still works on top, as on every engine.
- **Expression.** The FM-1's keys give velocity and nothing after it. A wind player shapes every note with the breath,
  so BREATH on the tape's automation, an LFO on K1, or MIDI in is where a held note comes alive. A22's MIDI in takes no
  breath controller (CC 2), expression (CC 11) or aftertouch today. Adding them belongs with the MIDI-in work already
  listed in [the hub research](notes/hub-research-2026-11-27.md) (bend, mod wheel, sustain), and would make WIND worth
  more.
- **Tests,** in the engines' style: every algorithm audible (`tests/basics.c`); the tuning and register check, within
  5 cents and in register across the range at the default knobs, at each knob's ends and at velocities 1 to 127; the
  two cores the same to the bit; the reach-only clear the same to the bit as clearing the whole row (as
  `tests/sleep.c` holds WIRE's); a voice changing model mid-note reading nothing of the old one.

## Algorithms to try (by ear)

Only SAX blown at 0.2, CLARI and FLUTE were measured. These are parameter variants of them, untested:

| Algorithm | From |
|---|---|
| ALTO | SAX as measured |
| TENOR | SAX an octave down, darker TONE |
| SOPRANO | SAX an octave up, blown further along the bore (0.3) |
| CLARI | CLARI as measured |
| BASS-CL | CLARI an octave down |
| OBOE | CLARI with a lower reed offset (0.6), an octave up |
| FLUTE | FLUTE as measured |
| PAN | FLUTE with more air, less vibrato |

## For the owner to decide

1. **By ear:** WIND against CYCLE REED, from the listening files. If WIND is not clearly better, stop here.
2. **Mono or poly.** A wind instrument plays one note, and slurs need it (MONO's legato priority). Poly allows a sax or
   flute section. The prototype is poly with legato on a reused voice.
3. **The sax's register:** the per-pitch table is the work that makes it playable. A first version could ship CLARI and
   FLUTE and add the sax once the table holds a phrase.
4. **Brass:** leave it out, as recommended, or study a lip model separately.
5. **Slot 15** for WIND, with the multi-model engine moving to 16.
6. **The patents:** a check before release.

## If it goes ahead

1. Move `ks_buf` where WIND can use it; port the prototype into `core/inst_wind.c` with the clears above, its knob
   windows, its tuning tables and the sax's pressure table; draw its picture. Keep STK's notice in the file.
2. The tests above, and `build/a22cores` before and after: every existing section the same to the bit.
3. CI's image size; then the chords table and the jam on the FM-1, with the owner's go-ahead.
4. The algorithms by ear, then the README, the site and the screen reader's words.

## The listening files (`local/wind-spike/`)

Each comes dry and again through A22's PLATE (`_plate`), at the same loudness (rms 0.12, peaks under 0.95), with a
plain amp envelope (6 ms up, 150 ms down).

| File | What |
|---|---|
| `wind_sax.wav` | A slurred phrase in D minor, C4 to D5, 92 BPM, velocity 100. BREATH 0.20, REED 0.85, and REED 0.75 on the last D5: a per-pitch table done by hand, so every note is in its register |
| `cycle_reed_sax_phrase.wav` | The same phrase on CYCLE REED at its home knobs (WAVE 44, SCAN 16, SPREAD 24, FILTER 74: the alto sax waves) |
| `wind_clarinet.wav` | E3 to E4 and back, slurred, velocity 90, default knobs |
| `wind_flute.wav` | D5 to D6 and back, slurred, velocity 90, default knobs |

There are no brass files: STK's brass is mostly silent.
