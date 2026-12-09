# Changelog

A22's own history starts here. It is derived from h1 as of its 0.3.0; h1's history is in
[jakehandy/h1's CHANGELOG](https://github.com/jakehandy/h1/blob/main/CHANGELOG.md).

## 1.0.1

Identity `FM-1_4122010001`. Released 2026-12-09. Faster engine code and more room in the flash, a fixed preset box, and
corestat across all fifteen engines, from gabrii's pull requests (#37, #38, #39); no new features, and every engine
sounds the same to the bit as in 1.0.0. Run on one FM-1 with CI's test packages of the same code, timed back to back
against 1.0.0 the same day (eight-note chords, PLATE), no crash recorded, the four projects unchanged to the byte:
- the image is 548,896 B of the 581,564 B slot (1.0.0: 572,104 B, so 23 KB more room); SRAM keeps 10,424 B free
  (1.0.0: 8,792 B);
- all 120 algorithms (#39's code): 49.8% of the audio time on average (1.0.0: 50.0%), peak 71% (1.0.0: 73%), 44 frames
  a second on average; no late or shed audio; idle with each of the eight effects unchanged;
- PERC 48.9% on average and 66% at its peak (1.0.0: 56.4% and 73%), 46 frames a second (39); WIRE 53.2% and 61%
  (55.2% and 64%); STACK as 1.0.0 (55.2%, peak 67%); MONO about 2 points over 1.0.0 (peak 41%);
- the second core's stack at most 564 B deep of its 2,816 B.

**Engines**
- ANALOG and WIRE's voices now run from RAM, as seven engines already did (nine of fifteen now). Their renders are
  smaller: ANALOG's from 21,234 B to 5,996 B, SHAPER's from 16,800 B to 7,766 B; what does not change within a block
  (detune ratios, decay constants, filter settings) is worked out once a block instead of once a voice.
- PERC works only on the modes still sounding, packed before the sample loop: its heaviest algorithm, GAMELAN, peaked at
  72% of the audio time and now 66%.
- STACK keeps 1.0.0's render: the shorter one timed slower on the FM-1 (STACK CHOIR 19 frames a second against 21).

**Screen**
- The preset and FX box keeps one width, so its eight dots stay inside the frame on short names (PAD, 808, OFF) and the
  box no longer jumps as ALGO turns. `tests/basics.c` checks every preset and effect name.

**Tests**
- `tests/corestat.c` measures all fifteen engines (eighteen scenarios), takes a name prefix, and fails when one core and
  two sound different.

## 1.0.0

Identity `FM-1_4122010000`. Released 2026-12-03. Fixes from a review of 0.9.0; no new features. Run on one FM-1 (CI's
test package of the same code), installed over 0.9.0 with the fast install, first try, no crash recorded:
- the image is 572,104 B of the 581,564 B slot; SRAM keeps 8,792 B free;
- eight-note chords on WIND's eight algorithms with PLATE: 36% of the audio time on average, peak 39%, 58 to 62 frames
  a second;
- the four projects unchanged to the byte over the install;
- a four-bar house loop (bass, four-note stabs and a lead) played in over MIDI on ANALOG SUPER, STACK JUNO, SHAPER
  CZ-SAW and WIND ALTO: peak 60% of the audio time (ANALOG SUPER), 35 to 58 frames a second, no late or shed audio.

The Firmware Hub reported no problem on a unit with the newer flash chip (UC25HQ80). The stems and the loop's MIDI in a
DAW are still to be checked.

**WIND**
- A voice taken over while it sounds (a stolen one) could read samples the note before it never cleared, for up to
  about 15 ms on CLARI and BASS-CL. It now keeps its bore only once its note has written the whole row, and starts
  clean before that. `tests/wind.c` checks takeovers at 13 delays over a row of junk.
- Fewer jumps to the wrong register at knob and velocity extremes. The breath no longer comes in faster with velocity
  (it spanned about 3 to 9 ms), and the tuning and the saxes' bands are fitted again (`tools/wind_sax.c` now under
  eighteen conditions, checked at nine pressures across each band). A new sweep, `tools/wind_sweep.c`: every key from
  F2 to G6 with BREATH and REED each at 0, home and 100, velocities 1, 64 and 127, and ENV VEL at 0, 60 and 100 (4,131
  settings an algorithm). CLARI, BASS-CL, OBOE, FLUTE, PAN and SOPRANO now hold their register on all of them (0.9.0:
  5 to 173 slipped); ALTO slips on 10 and TENOR on 4, all with BREATH at 100 (0.9.0: 84 and 72). On 300 random
  settings an algorithm, ALTO and SOPRANO slip on 3 each, the rest on none. A sax's band is a single pressure on 5
  (ALTO), 4 (TENOR) and 1 (SOPRANO) of its semitones.
- An instrument's bottom note bent or tuned a little flat (TUNE, a glide, the LFO) jumped an octave up; it now folds
  only half a semitone under the range, as it does over the top. `tests/wind.c` plays the bottom keys bent.
- The picture's clock wraps every ten seconds, so it keeps moving after days on.

**Projects**
- SAVE + REC, SAVE let go and pressed again with REC still held: SAVE's hold reset the knobs (KEYS RESET, then the
  engine, then ALL RESET). It is SAVE + REC again now, and resets nothing.
- A question (DELETE P2? AGAIN, CLEAR SNAP 3? AGAIN) is dropped by an empty project's or snapshot's key and by a knob
  turned, as it already was by any other button.
- A delete is refused while a take goes in (RECORDING), as a save and a load are.
- A delete zeroes the project's newest copy last, so a power cut part-way leaves it as it was, never as an older copy;
  and a save given up for a take is not asked again once a delete of that project is waiting.
- `tests/projpanel.txt` cases 21 to 24 and `tests/projects.txt` case 11; case 19 now pins that the save under way goes
  in before its delete.

**Docs**
- The site's hotkeys, FAQ and manual give the project keys as 0.9.0 made them (save to an empty project, SAVE OVER,
  delete). The STK waveguide patents are checked as lapsed (`docs/SPIKE-wind-engine.md`). Counts at 120 algorithms.

## 0.9.0

Identity `FM-1_4122000900`. Released 2026-12-03. A fifteenth engine, WIND, and the project keys
(docs/PLAN-project-keys.md). Run on one FM-1 (CI's test package of the same code), installed over 0.8.1-test with the
fast install in 22 s, no crash recorded:
- the image is 571,984 B of the 581,564 B slot; SRAM keeps 8,792 B free (600 B past the 8 KB spare);
- eight-note chords on WIND's eight algorithms (the effect asleep, MIX 0): 35% of the audio time on average, peak 38%,
  55 to 61 frames a second;
- the four projects unchanged to the byte over the install; the owner played WIND and the project keys (save, load,
  delete) by hand.

**Projects**
- **SAVE + the key** on an empty project saves to it, as SAVE + a white key does to an empty snapshot; on a project
  that holds something it loads, as before. `P2 EMPTY` is gone from that gesture. `tests/projpanel.txt`.
- Saving over another project asks first: **SAVE + EDIT + the key** on a project that holds something and isn't the
  one you're in (the last saved to or loaded) says `SAVE OVER P3? AGAIN`, and the same keys within three seconds save.
  Saving back to the project you're in, or to an empty one, goes straight in. A project a computer writes, or that is
  deleted, or a tape cleared with CLEAR ALL, leaves you in no project. `tests/projpanel.txt`, `tests/projfiles.py`.
- Delete on the panel: **SAVE + REC + the key** asks `DELETE P2? AGAIN`, and the same keys within three seconds delete
  the project (`P2 DELETED`); an empty one says `P2 EMPTY`. A save or load of it still waiting goes, and a computer's
  write to it is given up (the panel wins, as for a save). The same with a white key empties that snapshot (`CLEAR SNAP
  3? AGAIN`, then `SNAP 3 CLEARED`). With SAVE held, REC records nothing, clears nothing and asks no CLEAR ALL, and
  SAVE's hold resets nothing. `tests/projpanel.txt` cases 16 to 20, `tests/projfiles.py`.

**WIND, engine 15: blown instruments, physically modelled**
- The Synthesis ToolKit's saxophone, clarinet and flute (Perry R. Cook and Gary P. Scavone, MIT-style), ported to the
  core's C with their maths unchanged: the breath blows a reed (or a jet, the flute) at the end of a bore, and the bore
  plays the note. ALTO, TENOR, SOPRANO, CLARI, BASS-CL, OBOE, FLUTE and PAN; BREATH, REED, VIBRATO and TONE. Poly:
  each note its own bore (a voice taken over while it sounds, a stolen one, keeps its bore ringing). The vibrato comes
  in a quarter second after a note starts: the saxes' on the pitch (the player's jaw), the others' on the breath.
  [docs/SPIKE-wind-engine.md](docs/SPIKE-wind-engine.md) is how it was chosen and measured.
- STK's models go out of tune (the sax a sample flat, the flute up to 30 cents) and jump to another register outside
  narrow settings. WIND carries a tuning table for each algorithm (`tools/wind_tune.c` fits it), keeps the breath and
  the reed where each model plays the note itself (a flute's lowest notes blown gently), and plays a note past an
  instrument's range an octave in: ALTO D♭3 to E♭5, TENOR F2 to D5, SOPRANO E3 to F#5 (this sax model only overblows
  above; at the default octave ALTO's top four keys and SOPRANO's top one sound an octave down), CLARI and BASS-CL the
  whole keyboard, OBOE B♭3 to C7, FLUTE and PAN B3 to C7. A sax plays its own
  register only in a narrow band of pressure just over where it starts to sound, and the band moves from semitone to
  semitone: each sax carries a table of it (`tools/wind_sax.c` fits it under fourteen playing conditions, knob
  corners and bent pitch among them), and BREATH and the velocity move within it (at four semitones it is a single
  pressure). REED moves a sax's reed only a little (0.45 to 0.55 of STK's stiffness: beyond, it leaves the band).
  Every algorithm is within 5 cents and in its own register on every key from F2 to G6, at velocities 1 to 127, at
  each knob's ends, with VIBRATO at 100 and bent a third of a semitone either way (`tests/wind.c`: every fourth key in
  the suite, every key with `-DWIND_STEP=1`). Off what was fitted, 300 random knob and velocity settings a sax: CLARI
  to PAN all hold; the saxes slip an octave on 4 (ALTO), 5 (TENOR) and 9 (SOPRANO) of 300.
- A glide or the LFO on pitch that crosses the end of an instrument's range jumps the note an octave there.
- No RAM of its own: a voice's bores live in WIRE's row for that voice, and a note clears only what it can read, the
  same to the bit as clearing the whole row (`tests/sleep.c`). On this Mac the models are the cheapest engines A22
  has (2.8 to 3.6 ms a second for eight voices, FM-4 KEYS 10.7). A fresh note over a row full of another's samples
  plays the same to the bit as over a cleared one, on every key from F1 to G7 with the pitch bent (`tests/wind.c`).
- `tests/cores.c`: the 112 sections of the fourteen engines before WIND are the same to the bit; WIND adds eight, and
  the five after them follow WIND now (the walk through PRESETS reaches it after SKINS).

## 0.8.0

Identity `FM-1_4122000800`. Released 2026-12-02. Chord pads and a chord loop for the DAW, four projects kept on the
FM-1 and as files over USB, USB audio stems, and PUNCH's sweeps over a beat. Run on one FM-1 (CI's test package of the
same code), no crash recorded:
- the image is 563,112 B of the 581,564 B slot; SRAM keeps 8,856 B free (664 B past the 8 KB spare);
- eight-note chords on all 112 algorithms under PLATE (MIX 38): 50.0% of the audio time on average, peak 74% (PERC
  GAMELAN), 43 frames a second on average, the fewest 21 (STACK CHOIR);
- the eight pads of BALLAD 3 each play their chord with every note ended; two held take 44% of the audio time (the
  effect asleep, MIX 0, as in what follows);
- the chord loop, four bars written with EDIT + a pad key, plays each chord on T1's MIDI channel and its root an
  octave down on T2's: 45% of the audio time (peak 60%) at BLOCK, peaks of 63-64% at PULSE, UP and OFFBEAT, no late
  audio; stopping the tape ends every note it started; with the review's fixes (their own test package), T1 muted
  under a held chord ends its four notes and the bass plays on, unmuted strikes it again, and T1 sent to MIDI under
  it keeps the MIDI notes while its voices stop (42% of the audio time to 23%);
- the projects: the working tape saved to P3, the tape cleared, P3 loaded back (LOAD P3? AGAIN first), and the tape
  played the same notes on each track; P3 deleted over USB, the other projects unchanged to the byte.

Settings and the tape saved by 0.1.0 to 0.7.2 load as before. The saved state is version 6 now: firmware
older than 0.8.0 starts with its defaults instead of reading it (below). Not yet recorded in a DAW: the stems and the
chord loop's MIDI.

**Chord pads**
- **Hold ARP** opens CHORDS, a page of its own; GLO's CHORD subpage moved there, and EDIT + GLO works as before.
- MODE **PADS**: the eight white keys from the lowest F play eight chords, from 24 sets (POP, BALLAD, SOUL, LOFI, JAZZ,
  CINEMA, HOUSE, DARK, three each), in the KEYS root or the lane's while the tape plays. The screen shows each chord and
  its numeral. The tape, STEP, the arpeggiator, HOLD, STRUM and MIDI out get the notes. On KIT and SKINS the keys stay
  drums.
- VOICING **SMOOTH**: each chord takes the inversion closest to the last one.
- CHORD PLAY shows the last chord on a keyboard.
- The set is kept in a byte the saved state had spare; with sprint 2 the state became version 6 (below). Before it,
  older firmware read PADS as OFF and SMOOTH as CLOSE.
- Fixed: HOLD switched on while a key or a MIDI note was held left it sounding after HOLD was off again. HOLD now
  keeps it, and MIDI's all notes off ends a MIDI one.
- `tests/pads.c` and `tests/pads.txt`. Timed on the FM-1 (above).

**CYCLE: KEYS out, for flash**
- CYCLE's KEYS bank (piano and electric piano as single cycles, which keep neither a piano's attack nor its decay;
  ELECTRIC and FM-4 play keys) is taken out: 16.5 KB of flash for the chord loop. Its two places are now **STR+RD**
  and **STEP-S+R**: STRING on the left and REED on the right, SPREAD bringing the reed in (at 0 they are STRING).
  The other three banks are the same to the bit. A song saved on KEYS or STEP-KEY plays the blend.

**Your own chord pads**
- CHORDS' K3 **TYPE** and K4 **INV** edit the pad last played. Keys held beside the pads with **EDIT + GLO** store
  their chord in it, named when it is a known one (`PAD 1 F# MAJ`), MEM when not. An edited pad has a gold dot.
- SET over edited pads asks `NEW SET? TURN AGAIN`: a second turn, after a pause and within three seconds, takes the
  new set.
- The saved state is version 6: version 5 with the edited pads appended. Settings and projects saved by earlier
  releases load as before. **Firmware older than this cannot read settings or projects saved by it**: it starts with
  its defaults, and its project load refuses them.

**The chord loop**
- A chord progression on the tape, to drive a DAW. CHORDS' new second subpage, **CHORD LOOP**: K1 BAR and K2 CHORD
  (a pad, REST or none) for each bar; **EDIT + a chord key** writes that pad to the bar, plays it and moves on. Eight
  cells show the bars with their chords and the playhead.
- While the tape plays, the chord in force plays on the **CHORDS** track (T1) and its root an octave down on the
  **BASS** track (T2), each on its track's MIDI channel; CHORD PLAY's K3 and K4 choose OFF or T1 to T4. It is never
  recorded, and every note it starts ends, whatever stops or moves the tape. A drum engine on either sends MIDI only.
  Muting a track under a chord ends its notes there, MIDI too, and unmuting plays them again; MIX OUT turned under it
  starts or ends the voices only. TAPE LANE marks a chord bar with its pad (P3), the deck's header names the chord sounding, and a chord in the scale
  gives its bar the degree KEY tracks follow, unless the bar has a DEG.
- **MIX OUT** (MIX's sixth subpage): a track can send MIDI and stay silent, for the keys, the arpeggiator, STEP, the
  tape and the loop; it takes no voices. HOME's top bar says MIDI in gold on such a track, and a key played on it with
  no computer listening says `MIDI ONLY: NO USB`.
- The chords are kept in the tape's lane entries, in a byte older firmware zeroes: it loads the tape without them. The
  tracks and MIX OUT are kept in the saved state's spare bytes. `tests/loop.c` and `tests/loop.txt`. Timed on the FM-1
  (above); not yet recorded in a DAW.

**Chord feel**
- CHORDS' fourth subpage, **FEEL**. **STYLE** plays the loop's chord and bass held for the bar (BLOCK, as before),
  struck again every eighth (PULSE), rolled up a sixteenth a note after the bass (UP), or only on the eighths between
  the beats (OFFBEAT; 6/8 in dotted quarters, 7/8 as 2+2+3). **HUMAN** puts each note of the loop, and each of a pad's notes after its lowest, up to 25 ms late and up
  to 30 softer, note by note; chord memory and single keys stay as played. **SUGGEST** outlines in gold up to three
  pads that follow the pad in hand well, one a root, a fifth down first, and blinks their keys.
- Saved in the settings' spare bytes: no new version, and older firmware ignores them. At STYLE BLOCK and HUMAN 0 the
  loop sends what it did, to the byte. `tests/feel.c` and `tests/feel.txt`. Timed on the FM-1 (above); not yet recorded in a DAW.

**USB audio stems**
- The USB audio input has ten channels: the mix on 1 and 2 as before (the same to the bit), and T1 to T4 on 3-4, 5-6,
  7-8 and 9-10. Each track is taken as it goes into the mix, after its volume and pan, with the limiter's gain and
  MASTER as the mix has them; the effect, the master bus, TRICK, the punches and the metronome are on the mix only, so
  the tracks are dry. None of the stem work runs unless a computer is recording. A DAW sees a track per channel;
  `tools/a22_stems.py REC.wav --split DIR` splits a ten-channel recording into stereo files. Like h1's (its PR #73).
- `tests/stems.c` checks the core alone: each track on its own pair and nowhere else, a muted one silent, the mix the
  same to the bit with stems taken or not, nothing written while nobody records, and with the master bus flat the stems
  adding up to the mix to 0.3%, a loud chord bringing the limiter in. `tests/stems.txt` and `tools/a22_stems.py` check
  the same through fm1-base's simulator, MASTER at half; the fuzz records stems through a ring that wraps at an odd place.
- Costs: the USB audio ring grows from 2 KB to 10 KB and the stems take 2 KB, 11,024 B of SRAM in all (10,200 B free,
  2 KB past the 8 KB spare the build keeps); the image grows by 1,616 B to 556,240 B of the 581,564 B slot.

**Projects** ([#12](https://github.com/abektes/a22/issues/12); docs/PLAN-projects.md)
- Four projects kept on the FM-1 beside what plays, each the tape and every setting (the snapshots too) but TUNE and
  BRIGHT. SAVE + EDIT + F#, G#, A# or C# saves to project 1 to 4, playing or not, but not while a take goes in. SAVE +
  the key loads it, with the tape stopped. Over work changed since the last project save or load it asks first
  (LOAD P2? AGAIN: the same keys within three seconds). The load silences the sound as hold HOME does (CC 123 out),
  and the project's tape and settings then play and save themselves as always. With SAVE held, the keys that hold a
  project light up; the screen reader says each project toast.
- In flash: five slots of five sectors at 0xAF000..0xC7FFF (four projects and a spare), just under the tape's ring.
  A save goes into the spare with its header written last, so a power-off part-way leaves the old copy; another
  firmware's bytes there count as an empty slot. 0x97000..0xAEFFF stays free.
- Over USB: fm1-base's companion services (`companion = true`) list `project1.a22` to `project4.a22` as files. The site's new
  companion page backs them up into one zip and puts them back, and `base/tools/fm1_companion.py` does the same from a
  terminal. A project file put back under any number becomes that project; one whose body doesn't match its header is
  refused. Back them up before installing another firmware: it may write over them.
- Tests: `tests/projects.txt` (slots, a power-off mid-save, foreign bytes, a take mid-save, a full tape, a delete
  through a restart), `tests/projload.txt` (loading stopped and while playing, refusals, a restart after),
  `tests/projpanel.txt` (the keys, the question, the lights) and `tests/projfiles.py` (the companion's list, read,
  write, delete, a put cut short, busy, a panel save winning over a put); `tests/state.c` checks that TUNE and BRIGHT
  stay.
- On the FM-1 (CI test packages, no crash): saves while playing LATE 0 and HELD 0, a load LATE 0, projects kept
  through a power cycle, the companion's list, get, put and delete; idle 12-16% by effect; eight-note chords on all
  112 algorithms under PLATE 49.9% average, peak 74% (PERC GAMELAN); the jam's peak 77%, LATE 0.
- Costs, on top of the stems: the image grows by 7,296 B to 563,536 B of the 581,564 B slot (projects and fm1-base's
  companion with its files); 864 B more SRAM, 9,336 B free (1,144 B past the 8 KB spare the build keeps).

**PUNCH**
- LPF and HPF sweep over a beat of TEMPO instead of a bar, so they bite as soon as the key is down: at 118 BPM the LPF
  is at 250 Hz in half a second (it was still above 2 kHz a second in). The README's LPF said it opened from dull; it
  closes from bright.

## 0.7.2

Identity `FM-1_4122000702`. Released 2026-11-27. Performance and the newer fm1-base: SHIFT and TANK asleep again, saving
without a gap in the sound, the panel's own setup for the newer FM-1s, and seven engines rendering from RAM. Run on one
FM-1 (CI's test packages of the same code, each step on its own), no crash recorded:
- the image is 554,624 B of the 581,564 B slot; SRAM keeps 21,224 B free (13 KB past the 8 KB spare);
- with nothing playing 11-15% of the audio time by effect and 63 frames a second; SHIFT 12% after notes through it (16%
  on 0.7.1);
- eight-note chords on all 112 algorithms under PLATE: 49.5% of the audio time on average, peak 73% (PERC GAMELAN), 45
  frames a second on average;
- a four-layer loop jam (SHAPER, ELECTRIC, KIT, STACK) peaks at 75% (91% before the renders moved to RAM), 21-25
  frames a second, no late audio;
- SAVE with the tape playing: no audio half late, twice (one on 0.7.1); switched off and on, the FM-1 came back with
  what was saved, and the tape played.

Settings and the tape saved by 0.1.0 to 0.7.1 load as before: the state is still version 5 and the tape's format is
unchanged. Owners of a newer FM-1 (UC25HQ80 flash): please report how the screen looks.

**Audio time**
- SHIFT and TANK fall asleep again on the FM-1 once nothing sounds, as 0.6.0 meant them to: about 5 points of the audio
  time back with nothing playing. The FM-1 keeps denormals, so a filter's state decaying with nothing coming in stopped at
  the smallest float (1.4e-45, read off an FM-1 for SHIFT) and never reached the 0 their sleep waited for: SHIFT, from
  every start with it chosen, ran at 16% of the audio time instead of 11% until another effect was chosen and back.
  States below 1e-20 (-400 dB) are now 0 for the sleep's test, in DELAY, SHIFT and TANK; the sound is otherwise the
  same. `tests/sleep.c` (`denormals`) runs the four echo effects with denormals kept, as the FM-1 does.
- Dense loop jams have more room: seven engines (PERC, FM-4, SHAPER, STACK, HAZE, ELECTRIC and KIT) render their voices
  from RAM instead of flash, out of the way of the instruction cache the screen's drawing shares. On the FM-1 a
  four-layer jam of SHAPER, ELECTRIC, KIT and STACK peaks at 75% of the audio time instead of 91%, and the screen keeps
  21-25 frames a second instead of 15-18; eight-note chords on each of those engines peak 1-2 points lower. ANALOG and
  MONO, still in flash, peak about 2 points higher. The sound is the same to the bit.

**Saving**
- Saving no longer stops the sound for a moment. A save erases a 4 KiB sector of flash first: that ran as one stretch
  of about 18 ms with the interrupts off, so SAVE with the tape playing, and the tape's own flash made ready after a
  stop, left an audio half unplayed. The erase now goes in steps of about 1 ms with the sound running between them
  (fm1-base's sliced erase). A flash part that can't pause an erase is waited out as before; PERF's new HELD says how
  many erases did that since the start.

**Screen**
- The panel gets its own full setup at start (porch, gate voltages, VCOM, supplies, 60 Hz, gammas), as M-VAVE's
  firmware sends it. Newer FM-1s (with the UC25HQ80 flash) showed washed-out colours or a blank screen without it
  (h1 0.3.1 found the same). On an older FM-1 nothing changes. Owners of a newer FM-1: please report how the screen
  looks.

**Platform**
- Built on fm1-base `3039770` (2026-11-26, was `c8e0599`) and felucca-bsp `fdd709f`. What A22 gets from it: USB host
  resets that wait longer for a keyboard slow to answer, and a keyboard's bulk MIDI endpoint declaring a high-speed size
  taken (a Casio PX-160 said NOT MIDI: jakehandy/h1#54, #72); MIDI to a computer that is not reading dropped instead of
  queued (A22 sends clock all the time); MASTER no longer zippering while USB audio is full; a SysEx stream that was
  never ended let go.

## 0.7.1

Identity `FM-1_4122000701`. Released 2026-11-26. Fixes from h1's issues that apply to A22 too: SAVE while the music
plays, the tape's flash made ready a sector at a time, and the white keys left to the player off the SEQ page. Run on
one FM-1 (CI's test package of the same code, 4f839c3), no crash recorded:
- the image is 554,928 B of the 581,564 B slot; with nothing playing 11% of the audio time and 63 frames a second, as
  0.7.0;
- with a take playing, the white keys lit only the notes sounding on HOME, and the tape's place on the SEQ page;
- SAVE pressed with the tape playing, after the engine was changed: one audio half late in that moment (none before or
  after). Switched off and on with the tape still playing, the FM-1 came back on that engine, and the tape played;
- the ring moved to its next slot over dense overdubs and, stopped, erased the old one: 5 sectors, at most 18.6 ms of
  erase in one frame (one sector; five in one frame before).

Settings and the tape saved by 0.1.0 to 0.7.0 load as before: the state is still version 5 and the tape's format is
unchanged.

**Panel**
- The white keys show the tape or the step pattern, with its place running across, only on the SEQ page (and while
  steps are written). Anywhere else they light the notes that sound, as they do with nothing playing: a pattern's or a
  tape's place running over the keys was hard to play against (jakehandy/h1#49, as h1 0.3.1 does). `tests/tracks.c`.

**Saving**
- SAVE saves the settings at once, even while the tape or the step pattern plays, and says SAVED. Since 0.4.0 a save
  waited for silence, so settings changed while the music kept going were lost if the FM-1 was switched off before it
  stopped, SAVE or not (the step pattern, the mixer, snapshots, engines and knobs; the tape itself was kept). A save
  erases flash, which can stall the sound for a moment; after SAVE that now happens at once, playing or not. Changes
  without SAVE still wait for silence. As h1 0.3.1 does for jakehandy/h1#39's steps. `tests/statesave.txt`.
- The tape's flash is made ready a sector a frame. Once the tape stopped and nothing sounded, A22 erased a whole slot
  of its ring, five 4 KB sectors, in one go: the sound and the keys stalled for the lot, so a key struck just then came
  late, and the key lights could flicker (what h1 heard as a crackle at the start of play and a dropout with the LEDs
  flickering, jakehandy/h1#64 and #58). Each sector now goes in a frame of its own, as h1 0.3.1 does, after a start
  that failed too. The tape and where it is kept are unchanged. `tests/ringerase.txt`.

**Inside**
- The PERF line (MIDI CC 119 to a listening screen reader) ends with `ERASE n max`: the ring's sector erases since the
  last PERF, and the most erase time in one frame, in microseconds. `tools/fm1_profile.py` prints it.

## 0.7.0

Identity `FM-1_4122000700`. Released 2026-11-26. MIDI out for a DAW, a tape that follows the key (KEY and LANE), and
PUNCH. Run on one FM-1 (CI's test packages of the same code, e6c6413 and ce94c90), no crash recorded:
- the image is 554,608 B of the 581,564 B slot. To make room, STACK and ELECTRIC are back to one render for all
  their algorithms (0.5.0 gave each algorithm its own): the sound is the same to the bit, the audio time a little
  higher. With eight-note chords and PLATE, STACK peaks at 70% (CHOIR) and ELECTRIC at 54%, no half missed and no
  voice let go;
- each punch held over an eight-note chord on STACK CHOIR with PLATE: 70 to 74% at the peak, none missed or let go;
- KEY and LANE checked by the notes the FM-1 sends: a part recorded on 0.7.0 moved up 2 for ROOT up 2, and a
  I-IV-V-vi lane moved it +0, +5, +7 and +8 or +9 bar by bar, pass after pass; a tape from 0.6.0 plays as recorded;
- MIDI out: each track on its own channel, recorded in Studio One on four tracks; the clock measured at TEMPO, and a
  4-bar tape coming round within a clock of it for 11 passes.

Settings and the tape saved by 0.1.0 to 0.6.0 load as before: the state is still version 5.

**PUNCH**
- Hold FX and one of the eight white keys from the lowest F for a punch on the whole mix, while the key is held: BRAKE,
  ST 1/8, ST 1/16, ST 1/32, LPF, HPF, CRUSH, GATE. Other keys play notes, a second key replaces the first, and the
  key holds the punch after FX is let go. FX tapped alone opens its page on release; one used for a punch does not.
  With FX held first, SAVE and EDIT do nothing; hold EDIT first, then FX, for the bypass as before.
- A strip at the bottom of the screen shows the eight punches, the held one lit, with a toast (PUNCH ST 1/16); FX's
  light is on while it is held, and the screen reader says PUNCH once FX is held (not on a tap), then the punch's name.
- Recording or overdubbing on the tape records the punches on the track in hand, and they play back on the whole mix
  (not on a muted track). CUT, PASTE and clear treat them like knob moves, REV swaps their starts and ends, and a
  punch ends at stop and at the wrap (and where a take ends, if you still hold it). One held by hand wins over the tape's. Punches do not go over MIDI.
- Tapes saved with punches load in 0.6.0 without them (it drops what it does not know).

**LANE**
- TAPE has a third subpage, LANE (SEQ, then SELECT twice): BAR, ROOT, SCALE and DEG, one entry at most a bar, 32 bars.
  Tracks with KEY on play the tape in the key in force and move each note DEG - 1 steps up the scale (IV: C E G in
  C major plays F A C; DEG does nothing in CHROM). A field no entry has set comes from GLO's ROOT and SCALE, and
  DEG I: each field holds from the latest entry that sets it, from bar 1, with no wrap. Drums never follow.
- A change applies from its bar's first tick; sounding notes keep their pitch. Live keys and chord memory's SCALE
  mode snap to the key in force while the tape plays (not DEG), GLO's when it is stopped; STEP ignores the lane.
- Recording over a DEG bar on a KEY-on track stores the note moved down DEG - 1 steps, so it plays as played; a note off the bar's scale is stored as played.
- Entries belong to the whole tape: CUT, PASTE and holding REC leave them, CLEAR ALL clears them, a tape with only
  entries is not empty, an entry keeps its tick when METER changes, and BARS turned down keeps entries past the end.
- The cells show a bar each (entry bars bright, inherited bars dim, a minor degree's numeral underlined), the DECK
  subpage marks entry bars and shows the key in force while playing (D MAJ . IV). The screen reader says NONE for "-".
- Tapes saved with a lane load in 0.6.0 without it and without punches; their notes play as recorded.

**The tape follows the key**
- MIX has a fifth subpage, KEY (SEL, then SELECT four times): T1 to T4, OFF or ON (DRUM on a KIT or SKINS
  track). A track with KEY on plays its tape in GLO's KEYS ROOT and SCALE, from the key each note was recorded in:
  a seven-note scale keeps a note's place in the scale, any other shifts it by ROOT and snaps. Drums never move.
- The tape remembers each note's key, and the step pattern has one (its first written step's; clearing the whole
  pattern clears it). KEY is off to begin with, and tapes and settings from 0.6.0 and earlier play as recorded.
- The screen reader says the columns as KEY's knobs turn (T1 ON), and MIDI out sends the notes as they sound.

**MIDI out for a DAW**
- Each track goes out on its own MIDI channel, T1 on 1 to T4 on 4: the tape's and the step sequencer's notes on
  their track's, the keys' and the arpeggiator's on the track in hand's, each note-off on its note-on's channel.
  The knobs' CC 20 to 23 go out on the same channels, and so do the tape's recorded knob moves as it plays.
  HOME held sends CC 123 on all four. Playing on T1 sends what it sent before.
- MIDI clock, 24 a beat at TEMPO, all the time, with Start as the tape or the step pattern starts (before the note
  that starts it) and Stop as it stops. The tape jumping back to IN while it plays (BARS turned down, IN or OUT
  moved past it) sends Stop and Start again, and a computer that connects while the tape plays gets them when the
  tape next comes round to IN. When the USB queue is busy the FM-1 keeps its last places for note-offs, CC 123,
  Start and Stop, then the clock, then notes and knobs. A keyboard on USB host gets no clock, Start or Stop.
- A knob set over MIDI while recording plays back from the tape but is never sent back out (the tape marks it;
  earlier firmware loads such a tape as before).

**The tape's timing**
- The tape keeps its place in whole ticks and a fraction. Added up in one float, it lost a little of every 0.7 ms
  far into a long tape, and a 32-bar tape came round up to 7 MIDI clocks (about 150 ms at 120) off the clock in five
  passes. It now keeps to the clock pass after pass, at every SPEED and in REV. Notes on a long tape land a fraction
  of a tick from where 0.6.0 put them.

## 0.6.0

Identity `FM-1_4122000600`. Released 2026-11-25. More room for the audio in a dense loop jam
(`docs/PLAN-cpu-headroom.md`), and the sound otherwise the same to the bit (the two-core and corestat hashes are
unchanged from 0.5.0, and `tests/sleep.c` holds the two savings below that could have changed it). Timed and run on
one FM-1 (CI's test package of the same code, 2660a1e), no crash recorded:
- eight-note chords on all 112 algorithms with PLATE: 47.7% of the audio time on average, 72% at the peak, 45 frames a
  second (0.5.0: 50%, 75%, 42);
- the dense loop jam (`tools/fm1_profile.py jam`), which missed 35 and 22 halves on 0.5.0 at 104 and 106%: no half
  missed and no voice let go in two runs, 84 and 87% at the peak with four keys held on top, and none in 18 minutes
  of its tape playing (65% on average);
- DELAY, SHIFT, CHORUS and TANK with nothing playing: 10% each, as PLATE (13 to 15% on 0.5.0).

Settings and the tape saved by 0.1.0 to 0.5.0 load as before: the state is still version 5, and a tape saved while
the jam played came back after a power-off.

**Audio time**
- PLATE's two halves, the master bus's EQ and drive, each voice's gain, pan and declick, and the output now run from
  RAM on the FM-1, out of the way of the instruction cache both cores share, which the drawing keeps pushing the sound
  out of. About 5 KB. The engines' own renders stay in flash for now.
- The second core renders the larger half of an odd number of a part's voices, and each core does its own voices'
  gain, pan and declick, so the first core only adds them up.
- DELAY, SHIFT, CHORUS and TANK sleep once their line has run out, as PLATE does: with nothing playing they no longer
  walk their whole line every sample.
- A WIRE note clears only the part of its string it can read before it writes there itself, not all 2,048 samples
  (eight times over on a chord's attack, right when the audio is busiest).
- The tape's flash writes, a page a frame while a take is saved, wait while the renders are heavy and then go just
  after one, since each page holds the interrupts (the audio's too) off while it is written.
- The input scan runs at 5 kHz instead of 10, which frees about 4% of the first core. A key is counted within 2.2 to
  4.4 ms instead of 1.1 to 2.2, a knob spun past about 110 clicks a second loses steps, and the unlit buttons' glow
  is dimmer.

**Inside**
- PLATE and the echo effects share one 64 KB buffer (one effect runs at a time, and each clears its own on the way
  in): 48 KB of SRAM back, which the RAM code above uses part of.
- The PERF line (MIDI CC 119 to a listening screen reader) ends with `STAGE seq voices wait mix fx master`, the
  slowest render since the last PERF split by stage in percent of its block, and `FLASH n max`, the tape's flash
  writes and the longest in microseconds. `tools/fm1_profile.py` prints both.
- The tape's picture and white keys read the recorded events only when the tape has changed, not twice a frame.

## 0.5.0

Identity `FM-1_4122000500`. Released 2026-11-23. Timed and run on one FM-1 (CI's build of the same code,
52bd8db). Settings and the tape saved by 0.1.0 to 0.4.0 load with everything kept.

**Known issue**
- Now and then the FM-1 does not come back after an update. On one FM-1, two of five installs between 0.4.0
  and this release stumbled: once its USB went away at the switch to update mode, once it took about two and
  a half minutes to come back. If the installer says the FM-1 did not come back, give it a couple of minutes;
  if it still has not, unplug the USB cable and plug it in again (switch the FM-1 off and on if it still
  does not show) and run the install again: the update loader is waiting and finishes the write. Nothing is
  lost, and no crash was recorded. The cause is not found yet.

**Sound**
- A thirteenth engine, CYCLE: WAVE's player on four banks of fifteen single cycles of recorded instruments,
  from Adventure Kid Waveforms (AKWF, CC0 1.0, by Kristoffer Ekstrand; `docs/WAVETABLES.md`). STRING (cello,
  violin), REED (clarinet, flute, alto sax, oboe), KEYS (piano, electric piano) and VOICE, each from dark to
  bright, and the same four stepped (STEP-STR, STEP-RD, STEP-KEY, STEP-VOX): the place moves from whole wave
  to whole wave, with a glide of a few milliseconds between so nothing clicks, and SCAN set further so a note
  steps through the bank. The knobs are WAVE's. Each wave keeps its first 48 harmonics and its bank's
  shared phases, so a morph is within about 1 dB of the waves either side (`tools/akwf.py` says how they
  were picked). About 64 KB of flash. WAVE sounds the same to the bit: its tables are rewritten unchanged
  and its renders were compared before and after. `tests/basics.c` checks SPREAD on every CYCLE bank and
  that the STEP- algorithms step, on both sides alike (with SPREAD up the right side once jumped from wave to
  wave while the left glided); the two-core and DICE tests cover CYCLE with the rest.
- A fourteenth engine, SKINS: two drum kits made only of recordings, in KIT's layout (C kick, C# rim, D snare,
  E F G toms, F# hat, A# open hat, B ride or cymbal). STUDIO is an acoustic drum set: the house kit of
  [Virtuosity Drums](https://github.com/sfzinstruments/virtuosity_drums) (CC0, Versilian Studios and Karoryfer
  Samples), close mics: a snares-off kick, a centre snare and its cross-stick, a hand-muted low tom and a high
  tom played as three, closed and open hats, a ride; with VCSL's clap, tambourine and cowbell. (Picked by ear
  on a minimal lo-fi beat over VCSL's, whose kick was a concert bass drum cut short.) ORCH a marching and
  orchestral kit (concert bass drum, marching snare and rimshot, a rope snare, two tenor drums as three toms,
  clash cymbals held short and let ring, triangle, timpani, suspended cymbal). Each kit four ways: dry
  (STUDIO, ORCH), in a room (LIVE, HALL: a longer ring and two early reflections, read from the hit itself a
  little later, so no delay line, with no low end, so a kick is not thinned by copies of itself), tight
  (TIGHT, MARCH: gated, with a harder start) and vintage (VINTAGE, SHELLAC: fewer samples and steps, darker,
  driven). The closed hat cuts the open one short, the short clash the long one. Knobs TUNE, DECAY, TONE,
  ROOM; the ENV page's PUNCH (0 at the start) hardens the kick, snare and toms, as on KIT. Fourteen new hits
  (Virtuosity Drums' eight, pinned to one commit, and VCSL's six for ORCH), cut by `tools/samples/drums.py`
  into the pool KIT already uses (the rest are KIT's): 18,541 bytes of flash. KIT sounds the same to the bit:
  its 33 hits are cut again unchanged. Level matched to KIT on a bar of beats below the limiter; at full track
  volume SKINS is 0.4 to 2 dB under KIT (its hits peak higher). `tests/skins.c` checks every drum on every
  algorithm sounds and ends, the chokes, ROOM and the treatments; `tests/state.c` that a state from before
  SKINS brings it up as new. STUDIO's picks are settled; the algorithm names and ORCH's picks wait to be
  judged by ear. Its picture is a ghost in a shell, three layers: in the middle the ghost (the low end), a
  glow that swells on the kick; round it the skin, a membrane the snare, rim, clap and toms dent where their
  pan puts them, springing back; outside the shell, metal segments the hats and cymbals shimmer, pushed apart
  by the open hat and snapped shut by the closed one. ORCH's layers are octagons, STUDIO's round; LIVE and
  HALL send ghost shells drifting out, TIGHT and MARCH pull the layers in with short, sharp dents, VINTAGE and
  SHELLAC are gold, coarse and a little broken. TUNE spaces the layers, DECAY sets how slowly a dent springs
  back, TONE how bright the shell is, ROOM how many ghost shells.

- PERC rings with eight modes a note where it had four: each algorithm keeps its four as they were and
  gains four quieter, shorter ones (HANDPAN's and STEEL's beating doublets, MARIMBA's and KALIMBA's
  upper bar and tine modes, TABLA's head on up its near-harmonic series, WOOD's higher block modes,
  GAMELAN's split bronze, GLITCH's square roots), heard 13 to 25 dB under the whole. **Saved sounds change
  a little:** a tape or snapshot on PERC plays the new modes too (as loud as before, within 0.2 dB).
  SPACE from 60 up brings in two sympathetic strings, an octave and a twelfth over the note, struck by the
  mallet and the modes and ringing on after them; at SPACE's default (52) and below 60 there are none. A
  mode that has died away is not worked out until the next strike. On the FM-1, eight-note chords under
  PLATE peak at 74% of the audio time (GAMELAN; 51% before), 78% (HANDPAN) with RING and SPACE at 100.
  `tests/perc.c` checks that the new modes are heard on every algorithm, the strings, and every note
  sounding and ending.

**Playing**
- DICE. **EDIT + LFO** rolls the four knobs of the algorithm in hand. Each knob moves only so far from that
  algorithm's own setting, by a span chosen per engine knob: pitch-like and stepped knobs (KIT TUNE, FM-4
  RATIO, STACK CHORD) barely move, a feature an algorithm has off (CHIP's SWEEP and ARP) stays off, filters
  cannot close the sound and feedback, resonance, fold and grit stay below where they run away. For another
  algorithm, turn ALGORITHM and roll again. **EDIT + ENV** goes back to the knobs from before the last roll,
  and again to the roll, to compare them. A roll is a hand on the knobs: recorded while the tape records,
  sent as CC 20-23. `tests/dice.c` rolls every algorithm and checks the spans, the panel, and that a roll
  stays within 6 dB of how loud the algorithm is at its own setting (it measures -4.5 to +4.5 dB).

**Picture**
- Each engine's picture follows the track in hand: its share of the mix's level, its own sound before the
  effect, its own notes. It followed the whole mix, so in a jam a silent FM-4 pulsed with another track's chord.
  The top bar's meter and the FX page keep the mix. Played alone, a track looks as it did.
- FM-4's operators glide to a new algorithm's places (about 170 ms, and on to the next if ALGO keeps turning)
  instead of jumping. A new engine, or another track's, comes in over 140 ms as a page does; the engine's name
  leaves in 0.2 s instead of 0.43. When a busy jam slows the screen, the pictures keep their pace (they ran up
  to a fifth slow below 20 frames a second).

**Fixes**
- Keys and MIDI notes are read while the screen is drawn, at most a millisecond apart. They were read once a
  frame, and a busy jam draws a frame in 60 to 175 ms: a note shorter than that could start and end between two
  reads and never sound, nor go on the tape (in 0.1.0 to 0.4.0, and the takes of a dense jam came out lighter
  than played). A key waited up to a frame to sound, too. Keys are left to the frame while a button is held
  (SAVE and a key take a snapshot); MIDI from the first message that is not a note, with all after it, keeps its
  order and waits for the frame.
- CUT (EDIT + REC) of a track holding more than 512 events, knob moves included, wrote past the end of the
  clip's memory (in 0.1.0 to 0.4.0): only notes checked for room, so a take with a lot of knob movement could
  overrun it. Every event now needs a place; what does not fit stays on the tape, as notes always did.
  Found by the crash hunt; `tests/tape.c` cuts and pastes a take of 1,200 knob moves.

**Audio time**
- FM-4, ANALOG, STACK, SHAPER and ELECTRIC each have a render of their own for every algorithm, so the
  sample loop no longer asks which algorithm it is playing. The sound is the same to the bit
  (`tests/cores.c`'s section hashes equal 0.4.0's). On the FM-1, eight-note chords under PLATE: ANALOG 5.1
  points of the audio time lower, FM-4 3.2, STACK 3.0, SHAPER 2.2, ELECTRIC 2.1. About 53 KB of flash.
  (CHIP and MONO gained nothing within the drift between runs and keep their one render.)
- Measured on an FM-1 (eight-note chords held on all 112 algorithms with PLATE on, CC 119): average 49%,
  peak 74% (PERC GAMELAN). 0.4.0's 96 were 48% and 73% (FM-4 BASS); FM-4 now peaks at 71%, SHAPER at 70%,
  the new SKINS at 66% (HALL) and CYCLE at 43%. `tools/fm1_profile.py` times an engine,
  or all of them, on an FM-1 and fails past a limit.
- Loop jams hold far better than 0.4.0's, which a tester heard stutter, and slow to half tempo, at four layers
  of SHAPER CZ-SAW, ELECTRIC FELT and KIT WORLD. `tools/fm1_profile.py jam` builds that jam on an FM-1, as full
  as it gets: four-note chords, three notes or three drums on every sixteenth on each of the four tracks, two
  overdubs in other algorithms, and keys held on top, with PLATE. 0.4.0 missed 63 halves over it (from the third
  layer on; 113% of the audio time at its peak) and let 8 voices go to catch up, and as it read keys once a
  frame, its takes may have lost some of their shortest notes (Fixes, above). This release, with every note
  kept, missed 35 and 22 in two runs, from the overdubs on, peaking at 104 and 106%: at that density it is at
  its limit, and the screen slows to 11 to 25 frames a second. The renders above are the likely reason for the
  difference: the jam plays three of their five engines.

**Inside**
- The saved state is version 5: it has room for sixteen engines and twelve effects (there are fourteen and
  eight), and records how many effects it was saved with, as it already did engines. An engine or effect
  added later comes up as new in a state saved before it, without another version. Settings saved by
  0.1.0 to 0.4.0 (version 4) load with everything kept: `tests/state.c` loads a state written by 0.4.0's
  own core (`tests/state_v4.bin`, made by `tests/state_v4_gen.c`) and compares every table. Before, the
  loader took only its own version, so any change to the state would have reset everyone's settings.
  The state grows from 2,648 to 2,888 bytes of RAM. Going back to 0.4.0 or older afterwards starts with
  settings as new (they refuse a version 5 state); the tape is kept, as it is saved apart.

## 0.4.0

Identity `FM-1_4122000400`. Released 2026-11-22. Installed and run on one FM-1 (a development build of the
same code). The numbers go from 0.1.0 to 0.4.0 to keep clear of h1's own tags (0.1.0 to 0.3.0). Settings and
the tape saved by 0.1.0 load as they were.

**Sound**
- WAVE's SPREAD is heard over its whole turn. At 0 a note is now centred; before, each note's right side
  started at a random point in its wave, so most banks were already about as wide at 0 as at 100. Turned
  up, the right side blends in from a second oscillator that starts further into its wave, reads further
  along the bank and is detuned by up to about 15 cents (about 6 before). `tests/basics.c` checks that
  every bank is centred at 0 and grows wider at every quarter of the turn.
- DELAY's right echo stayed in its line only up to a point: from a base time of 0.495 s to 0.689 s (120
  BPM at 1/4 or 1/2, 60 BPM at 1/8) its 1.5x tap wrapped round to a 7 to 160 ms echo, a metallic comb with
  feedback. The right side is 1.5x the left where that fits, else 0.75x. `tests/echo.c` checks every TIME
  at 40 to 240 BPM.
- An effect brought back (another chosen, FX bypassed, or MIX turned to 0 and up again) started with its
  old tail: its buffers were kept frozen. It starts from silence now.
- An engine on two tracks ran its own clocks (ELECTRIC's tremolo and wow, STACK's and HAZE's drift,
  ANALOG's and MONO's PWM) twice as fast, three times on three tracks. Once a block now.
- STUTTER's 1/8 was cut short below 108 BPM (1/16 below 54) and went out of time: a length too long for
  its memory is halved instead.
- The README says which effects are sends (PLATE, DELAY, SHIFT, CHORUS, TANK) and which work on the
  whole mix (FILTER, LOFI, THUMP).

**Audio running late**
- A late audio half no longer plays at full level. With HAZE and two tracks on the tape, the FM-1 ran
  out of audio time from five held keys. Each half was written straight into the buffer the speaker reads
  and only then turned down by MASTER, so a late half went out at full level, whatever MASTER was set to
  (a tester's "full-volume static"). Each half is now rendered into a buffer of its own and copied in only
  while there is still time (fm1-base's `audio_aside`); a late one leaves the half before playing whole.
- Running late half after half also starved the screen, the keys and the MASTER knob. Now two late
  halves in a row let one voice go in about 10 ms: one already let go if there is one, then the tape's
  or another track's, and only then a key that is held. One at a time, and none for a single late half.
  CC 119's PERF line says LATE and SHED. `tests/overload.c`.
- HAZE works out its airy low-pass once a block instead of once a voice (the sound is the same to the bit).

**Tape and sequencers**
- Holding REC past three seconds no longer clears the whole tape at once, which was easy to do by accident
  (jakehandy/h1#49). It asks CLEAR ALL?, and the question stays on screen (and is spoken to a screen
  reader) until it is answered. A tap of REC within three seconds of letting go clears the whole tape.
  Anything else keeps it: waiting, another button, a key, an encoder, or another message covering the
  question. The track in hand is still cleared at 0.7 s, as before.
- SHAKE could not be left from the SEQ page's knobs (abektes/a22#1). Its settings took all four columns, so the knob
  that had just turned SHAKE on became GRAV, and in the simulator nothing on the page could change the
  mode. KNOB 1 is now MODE in every mode. In SHAKE the page has two subpages: MODE, GRAV, SPIN, BOUNCE,
  then (SELECT, or ARP again) MODE, CAGE, and SHAKE always opens on the first. GRAV, SPIN and BOUNCE each
  moved one knob to the right. In SHAKE, ARP on its own page now turns to the other subpage instead of going
  home, as on MIX, ENV and GLO.
- The simulator's ALGORITHM slider on the SEQ page sets the sequencer mode, as the FM-1's encoder does. It
  used to say PRESET and change the engine's algorithm.
- SHAKE's PLAY KEYS TO DROP sits inside the cage, on two lines; it ran across the cage's walls.
- Recorded notes no longer hang or burst (`tests/tape.c`):
  - With SNAP (on by default), a short note played just before a grid line got its end before its start,
    and sounded until the tape came round. Its end now moves with its start.
  - Muting a track while its note sounded left the note playing silently, and back when unmuted.
  - Turning BARS down, or moving IN or OUT, while the tape played past the new end fired every note at
    once. The tape starts again at the loop's beginning.
  - A take recorded in REV played back as held notes. REC in REV now says NO REC IN REV.
  - A key held into a take and let go during it recorded a lone end, which could cut a later note.
  - CUT left the notes it cut sounding and cut the end off a note begun before IN; past what its clip
    holds, it lost events. PASTE could paste a start without its end when the tape filled; now it
    pastes all or nothing (TAPE FULL).
  - Clearing one track let go of every track's notes; now that track's alone.
  - A take's first note was silent on the pass right after the take.
- MIDI's all notes off (CC 123), which DAWs send on stop and A22 sends when a USB keyboard is unplugged,
  stopped the tape and the pattern. Now it ends the notes played over MIDI, and the rest plays on.
- The TAPE EDIT page counts IN BAR from 1, as its toast does, and shows END for an OUT BAR that plays to
  the end (at or before IN BAR).

**Saving**
- After a start that failed (a crash or hang in its first 30 seconds), the saved tape was erased as soon
  as nothing sounded. It is kept until a new tape is saved over it.
- Step patterns, riffs, snapshots and knobs set over MIDI were not saved unless some other setting changed
  afterwards. They are saved as any setting is.
- A save erases flash, which stalls the sound for a moment, and it came while a reverb or delay tail, a
  rest of a playing tape, or the metronome was still heard. It waits for real silence now. SAVE says SAVE
  WHEN QUIET while it waits (it said SAVED).
- Holding SAVE to reset an engine left the track's step pattern on the old algorithm.
- A snapshot's LFO settings are checked on load, as a track's are.
- The engine's event queue keeps room for note-offs: full, it dropped one, and that note hung.

## 0.1.0

Identity `FM-1_4122000100`. Released 2026-11-21. Installed and run on one FM-1.

**Sound**
- Twelve engines in place of h1's sixteen instruments, synthesised but for KIT's short drum recordings (h1's
  PLUNK hits, CC0): FM-4, ELECTRIC,
  STACK, ANALOG, SHAPER, WIRE, HAZE, MONO (monophonic, with glide), KIT, PERC, WAVE and CHIP. Each has
  eight algorithms, and each algorithm starts from its own four knobs and keeps them.
- WAVE: eight banks of fifteen single-cycle waves (made by `tools/gen_wavetables.py`: eight main ones and
  seven real in-between shapes), each kept at six octave levels so high notes don't fold back, morphed with
  WAVE, moved along by SCAN as a note dies, spread in stereo.
- CHIP: 8-bit console voices: band-limited pulses in sixteenth duty steps, a stepped triangle, a noise
  register (long and short), arpeggios, pitch sweeps and CRUSH.
- Eight selectable effects (PLATE, DELAY, FILTER, SHIFT, CHORUS, TANK, LOFI, THUMP) with a send from each
  track, and a master bus with a three-band EQ and drive.

**Tape and sequencers**
- h1's loop becomes a four-track tape: each track keeps its own engine, algorithm, knobs, volume, pan, send
  and mute. 1 to 32 bars, 2,048 events, and knob moves recorded as automation.
- Tape speed (0.5x, 1x, 2x, reverse), tricks (brake, stutters), loop in and out bars, and cutting a track's notes to a clipboard and
  pasting them back.
- A MIX page: each track's volume, pan and FX send, and EDIT + SELECT or EDIT + MASTER for the track in hand.
  This replaces h1's volume per instrument.
- Riff and Shake join the arpeggiator's modes.
- Eight patch snapshots on SAVE + the white keys.
- Chord memory: one key plays a chord. MEMORY (hold a chord and press EDIT + GLO to store it), SCALE
  (chords from the KEYS root and scale) or SHAPE (eight fixed chords), with four voicings and a strum.
  Settings on GLO's new CHORD subpage.

**Panel**
- An EDIT + button shortcut's message is no longer covered by the track volume ring while EDIT is held.

**Picture**
- Colour vector graphics: each pixel is one of eight colour banks at one of 32 shades (h1 had one ink in
  256 levels).

**Performance** (measured on an FM-1, eight-note chords held on every algorithm with PLATE on)
- PLATE runs its two halves on the two cores, to the bit the same as on one, and sleeps while it and its
  input are silent: the audio's busiest moment went from 96% of its time to 81%, the average from 73% to
  54%, and with nothing playing from 38% to 10%. The screen draws about twice as many frames under load.
- Drawing does the same pixels in less time: an ellipse works out only the pixels near its edge, the top bar
  and knob strip clear without blending each pixel, and glows and gradient fills keep their state in
  registers. The big glows of ELECTRIC, STACK, HAZE, WIRE and PERC follow their knob, no longer the level, so
  they aren't drawn and sent again every frame. Over all 96 algorithms the screen went from 24 frames a
  second to 41 on average (STACK 13 to 27, KIT 20 to 48), and the audio's busiest moment from 84% to 74%.
- A faster sine table lookup for every engine; SHAPER's phase distortions and CRUSH no longer divide every
  sample.

**Fixes**
- Changing track (EDIT + PRESETS) kept the new track's engine and algorithm on the old one: going round
  T1 to T4 left each with the next one's engine. Each track keeps its own now.
- A key held while the track or the sequencer mode changed never let go of its note.
- A key pressed with the sequencer OFF and let go after the mode changed sent no note off over MIDI out, so
  a synth listening kept the note on (jakehandy/h1#56).
- A SHAKE ball that bounced out left the note it had just struck sounding for good, on the FM-1 and over
  MIDI out. It now leaves the picture and lets its note ring out first; a reused ball also ends its note
  on the tape.
- The tape's knob automation and varispeed (with pitch following speed) reached the other tracks' recorded
  parts but not the track in hand's.
- The white keys show all of a 64-step pattern (only its first 32 steps lit before), and the tape's notes and
  place while it plays.
- A loop left playing keeps every take through a power-off: saves pack into the ring's slots as records
  (h1 0.3.0's fix), where only three were kept before.
- A tape recorded long and then shortened (fewer bars, or new loop in and out bars) keeps the notes past its
  new end through a power cycle. The loader used to drop them while the running tape still had them.

**Under the hood**
- Saved state and tape have their own formats (`2A22`, `A22T`, ring `A22R`). h1's saves are refused, so
  a unit coming from h1 starts as new.
- Tests rewritten for A22 (`tests/run_tests.sh`), and the CI and release workflows build `a22.fwsc`.
