/* A22 - FM workstation core internals. Not for ports. */
#pragma once
#include <stddef.h>
#include "h1.h"
#include "mathx.h"
#include "gfx.h"

#define NVOICE 8
#define NSTEP 64                 /* step sequencer max steps */
#define NSNOTE 8                 /* polyphony per step */
#define NINST 15                 /* 15 engines: FM-4, ELECTRIC, STACK, ANALOG, SHAPER, WIRE, HAZE, MONO, KIT, PERC,
                                  * WAVE, CHIP, CYCLE, SKINS, WIND (new ones go at the end: a saved tape names engines by
                                  * number) */
#define NSLOT 16                 /* state slots for engines: room for one more than NINST (state version 5) */
#define NALGO 8                  /* 8 curated algorithms/presets per engine */
#define NTRACK 4                 /* 4-Track Virtual Tape (T1..T4) */
#define NSNAP 8                  /* 8 instant user patch snapshots (SAVE + white keys 1..8) */
#define NFX 8                    /* 8 selectable FX engines (new ones go at the end: a state names them by number) */
#define NFXSLOT 12               /* state slots for effects: room for four more than NFX (state version 5) */
#define NLEV 2048                /* tape events across all 4 tracks (notes + K1..K4 motion) */
#define NRIFF 64              /* Riff sequencer max steps */
#define NSHAKE 6               /* Shake max bouncing physics balls */
#define CTRL 32                  /* frames per control block (~0.72 ms at 44.1 kHz) */
#define SCOPE_N 512

#if defined(H1_DEVICE) && !defined(__APPLE__)   /* (the host simulator builds with H1_DEVICE too; Mach-O
                                                * has no plain ".pool" section, and the host needs none) */
#define H1_POOL __attribute__((section(".pool")))
#else
#define H1_POOL
#endif

/* ---- voices --------------------------------------------------------------------------- */
typedef struct Voice {
    uint8_t stage;               /* 0 off, 1 attack, 2 decay, 3 sustain, 4 release */
    uint8_t gate;
    uint8_t note;
    uint8_t idx;
    uint8_t part;                /* PART(inst, algo), 0 = unused */
    uint8_t seq;                 /* 1: started by tape/sequencer */
    uint8_t trk;                 /* 0..NTRACK-1 (tape track owner) */
    uint8_t vel;                 /* MIDI/step velocity 1..127 */
    uint8_t declick;             /* 1: stolen voice declick active */
    uint8_t shed;                /* 1: let go fast, the audio running out of time (eng_late) */
    uint32_t serial;             /* increments on every note-on */
    uint32_t stamp;              /* allocation timestamp */
    f32 pitch, target;           /* MIDI note (gliding) and target */
    f32 env, env_prev;           /* Amp ADSR */
    f32 menv, menv_prev;         /* Mod / Filter exponential envelope (0..1) */
    f32 vel_f;                   /* normalized velocity 0..1 */
    f32 age;                     /* seconds since note-on */
    f32 pan;                     /* -1..1 */
    f32 r1, r2;                  /* per-note randoms 0..1 */
    f32 ph[8];                   /* oscillator phases in turns */
    f32 s[16];                   /* instrument DSP state (filters, feedback, decays) */
    uint32_t u[4];
    uint32_t q[4];
    f32 last_l, last_r;          /* last stereo sample for seamless voice-steal declick */
    f32 tail_l, tail_r;
} Voice;

/* ---- saved parameters ----------------------------------------------------------------- */
typedef struct InstParams {
    uint8_t knob0[4];            /* default K1..K4 */
    uint8_t algo;                /* 0..7 */
    uint8_t env[4];              /* Amp ADSR: attack, decay, sustain, release (0..100) */
    uint8_t menv[4];             /* Mod/Filter Env: depth (0..100), decay (0..100), vel (0..100), punch (0..100) */
    uint8_t lfo[4];              /* shape (0..6), rate (0..100), depth (0..100), target (0..7) */
    uint8_t arp[4];              /* mode, rate, range/grav, gate/bounce */
    uint8_t mix[3];              /* [IP_CUT] volume cut 0..100, [IP_PAN] 0..100 (50=C), [IP_SEND] FX send 0..100 */
} InstParams;
#define IP_CUT 0
#define IP_PAN 1
#define IP_SEND 2

/* 4-Track Tape Track state: each track remembers its patch, mixer channel & mute */
typedef struct Track {
    uint8_t inst;
    uint8_t algo;
    uint8_t vol;                 /* 0..100 */
    uint8_t pan;                 /* 0..100 (50 = center) */
    uint8_t send;                /* 0..100 (FX send) */
    uint8_t mute;                /* bit 0 = mute, bit 1 = solo */
    uint8_t knob[4];             /* recorded K1..K4 snapshot (updated by automation during playback) */
    uint8_t env[4];
    uint8_t menv[4];
    uint8_t lfo[4];
    uint8_t has_snap;            /* 1 = track owns a recorded snapshot */
    uint8_t rsv;
} Track;

/* Instant Patch Snapshot (SAVE + White Keys 1..8) */
typedef struct Snap {
    uint8_t used;
    uint8_t inst;
    uint8_t algo;
    uint8_t fx_type;
    uint8_t knob[4];
    uint8_t env[4];
    uint8_t menv[4];
    uint8_t lfo[4];
    uint8_t fx_p[4];
} Snap;

#define H1_MAGIC 0x32324132u     /* "2A22" - isolated from h1 saves */
#define H1_VERSION 6u     /* 3: chord memory; 4: twelve engines (WAVE, CHIP); 5: room for 16 engines and 12
                           * effects (NSLOT, NFXSLOT), and how many effects it was saved with (nfx);
                           * 6: the chord pads a player edited, appended to version 5 */
#define H1_V5_SIZE 2888u         /* what version 5 saved: version 6's head */

/* Sequencer / Tape mode enums */
enum { SEQ_TAPE = 0, SEQ_STEP = 1 };
enum { ARP_OFF = 0, ARP_RIFF, ARP_SHAKE, ARP_UP, ARP_DOWN, ARP_UPDN, ARP_RAND, ARP_CHORD, NARPMODE };
enum { FX_PLATE = 0, FX_DELAY, FX_FILTER, FX_SHIFT, FX_CHORUS, FX_TANK, FX_LOFI, FX_THUMP };
enum { TAPE_SPD_HALF = 0, TAPE_SPD_1X, TAPE_SPD_2X, TAPE_SPD_REV };
enum { TRICK_OFF = 0, TRICK_BRAKE, TRICK_STUT8, TRICK_STUT16, TRICK_STUT32 };
#define TRICK_SMOOTH 16          /* with fx_master_block's trick: a punch's change, faded over 10 ms */
enum { PUNCH_LPF = 5, PUNCH_HPF, PUNCH_CRUSH, PUNCH_GATE };   /* punches 1-4 are TRICK's own */
enum { CLICK_REC = 0, CLICK_ON, CLICK_OFF };
enum { CHORD_OFF = 0, CHORD_MEMORY, CHORD_SCALE, CHORD_SHAPE, CHORD_PADS };   /* (PADS: a chord a white key) */
#define CHORD_MAX 6              /* notes a chord can have */
#define VOICE_SMOOTH 4           /* VOICING: CLOSE, OPEN, DROP2, +BASS, SMOOTH */
#define CHORD_NSCALE 6           /* SCALE's types: TRIAD, 7TH, SUS2, SUS4, ADD9, 6TH */
#define CHORD_NSHAPE 8           /* SHAPE's: MAJ, MIN, SUS4, 7, MIN7, MAJ7, POWER, OCT */

/* A chord pad as a record: the set's (chordsets.c) or the one a player made. */
#define NCHTYPE 20               /* the chord types, and the sets of eight pads */
#define NCHSET 24
#define CH_MEM NCHTYPE           /* a captured chord no type names */
typedef struct ChUser {
    uint8_t off;                 /* the root, semitones above the key's root, 0..11 */
    uint8_t type;                /* what it is called: a type, or CH_MEM */
    uint8_t inv;                 /* the lowest inv notes sound an octave up */
    uint8_t n;                   /* its notes, 1..CHORD_MAX */
    int8_t iv[CHORD_MAX];        /* and each as semitones above the pad's base (ch_base), low to high; the rest 0 */
} ChUser;

typedef struct H1State {
    uint32_t magic;
    uint8_t version;
    uint8_t inst;                /* active instrument 0..NINST-1 */
    uint8_t track;               /* active tape track 0..NTRACK-1 */
    int8_t octave;               /* -2..2 */
    uint8_t hud;                 /* 1: pin bottom knob strip on HOME */
    uint8_t keys[4];             /* root, scale, glide, hold */
    uint8_t glo[4];              /* tempo (40..240), swing (0..100), tune (0..100, 50=0), bright (20..100) */
    uint8_t seq[8];              /* [0] mode (TAPE/STEP), [1] bars log2 (0..5 -> 1..32), [2] meter (0..4),
                                  * [3] snap (FREE/1/16/1/8), [4] step grid (1/8,1/16,1/32), [5] click,
                                  * [6] multi-track (always 1 by default), [7] tape pitch-link (0=free, 1=tape) */
    uint8_t tape[4];             /* [0] speed (0.5x/1x/2x/REV), [1] loop_in bar, [2] loop_out bar (0=full), [3] trick */
    uint8_t fx_type;             /* 0..NFX-1 */
    uint8_t fx_on;               /* 1 = enabled */
    uint8_t fx_p[NFXSLOT][4];    /* 4 parameters per FX engine (slots from NFX on: unused) */
    uint8_t master[4];           /* Master Bus: LOW (0..100), MID, HIGH, DRIVE */
    uint8_t shake[4];          /* Shake: GRAVITY, SPIN, BOUNCE, SCALE */
    uint8_t riff_len;         /* 0..NRIFF */
    uint8_t riff_root;        /* base note for transposition (default 60) */
    uint8_t riff[NRIFF];   /* 0 = rest, 1..128 = MIDI note + 1 */
    uint8_t chord[4];            /* chord memory: [0] mode (CHORD_*), [1] type (SCALE: 0..5, SHAPE: 0..7),
                                  * [2] voicing (CLOSE, OPEN, DROP2, +BASS), [3] strum (0..100: 0..60 ms) */
    uint8_t chord_n;             /* MEMORY's shape: 1..CHORD_MAX notes */
    uint8_t chord_mem[CHORD_MAX]; /* its notes as semitones above its lowest (chord_mem[0] = 0) */
    uint8_t ninst;               /* engines it was saved with: slots from there on load as new */
    uint8_t nfx;                 /* effects it was saved with (version 4: 8): the same for effects */
    uint8_t rsv[2];
    InstParams ip[NSLOT];
    uint8_t knob[NSLOT][NALGO][4];
    Track trk[NTRACK];
    Snap snap[NSNAP];
    uint8_t steps[NSTEP][NSNOTE];
    uint8_t step_trk[NSTEP][NSNOTE];
    uint8_t step_vel[NSTEP][NSNOTE];
    ChUser pad[8];               /* the chord pads a player edited: pad[p] in force when pad_mask's bit p is set */
    uint8_t pad_mask;
    uint8_t spare[15];           /* 0 MIDI only, 1 CHORDS, 2 BASS, 3 STYLE, 4 HUMAN, 5 SUGGEST; 6.. free */
} H1State;

#define KNOBS(inst, algo) (st.knob[(uint32_t)(inst) < NSLOT ? (uint32_t)(inst) : 0u][(uint32_t)(algo) < NALGO ? (uint32_t)(algo) : 0u])
#define KNOBS_NOW(inst) KNOBS(inst, st.ip[inst].algo)
void knobs_default(int inst, int algo);
void knobs_home(int inst, int algo, uint8_t out[4]);   /* an algorithm's own K1..K4 (h1.c) */
void dice_roll(int inst, int algo, uint32_t *rng, uint8_t out[4]);   /* DICE: K1..K4 near home (dice.c) */
#define INST_VOL(inst) (100 - (st.ip[inst].mix[IP_CUT] <= 100 ? st.ip[inst].mix[IP_CUT] : 0))

#define PART(inst, algo) ((uint8_t)(1u + (uint32_t)(inst) * NALGO + ((uint32_t)(algo) < NALGO ? (uint32_t)(algo) : 0u)))
#define PART_SOME(p) ((uint32_t)(p) - 1u < (uint32_t)(NINST * NALGO))
#define PART_INST(p) (PART_SOME(p) ? (int)(((uint32_t)(p) - 1u) / NALGO) : 0)
#define PART_ALGO(p) (PART_SOME(p) ? (int)(((uint32_t)(p) - 1u) % NALGO) : 0)
#define NALGOS(i) NALGO
static inline int part_ok(uint32_t p) { return PART_SOME(p); }

extern H1State st;

#ifdef __clang__
#define SMALL __attribute__((minsize))
#define APART __attribute__((minsize, noinline))
#else
#define SMALL
#define APART
#endif

/* ---- instrument DSP block context ----------------------------------------------------- */
typedef struct Blk {
    f32 k[4];                    /* K1..K4 (0..1), smoothed + LFO modulated */
    int algo;
    f32 sr, isr;
    f32 lfo;                     /* -1..1 */
    f32 bend;                    /* semitones (tune + LFO + tape varispeed pitch) */
    f32 time;                    /* seconds since boot */
    f32 bpm;
    f32 step;                    /* delta time (CTRL * isr on first call per block, else 0) */
    f32 menv_amt;                /* 0..1 Mod/Filter Env depth */
    f32 vel_sens;                /* 0..1 velocity sensitivity */
    f32 punch;                   /* 0..1 transient punch */
} Blk;

/* ---- visualizer snapshot -------------------------------------------------------------- */
typedef struct VVoice {
    uint8_t on, gate, note, vel, seq, trk;
    uint32_t serial;
    f32 pitch, env, menv, age;
} VVoice;

typedef struct VBall {
    f32 x, y, vx, vy, hit;       /* Shake physics ball state for UI */
    uint8_t on, note;
} VBall;

typedef struct Vis {
    f32 t, dt;
    f32 k[4];
    int algo, algo_prev;
    f32 algo_t;
    f32 enter;
    int fresh;
    VVoice v[NVOICE];
    f32 level;
    f32 trk_lvl[NTRACK];         /* live per-track VU meters (0..1) for Mixer */
    f32 lfo;
    f32 beat;
    uint32_t notes;
    f32 last_pitch;
    uint32_t hand;
    f32 hand_pitch;
    const f32 *scope;            /* the whole mix, after the effect (the top bar's meter, the FX page) */
    int scope_pos;
    f32 own_level;               /* the track in hand alone, before the effect: what the HOME picture reacts to */
    const f32 *own_scope;        /* (same scope_pos) */
    VBall balls[NSHAKE];       /* Shake visualization */
    f32 tomb_angle;
    uint32_t *rng;
} Vis;

typedef struct InstDef {
    const char *name;
    uint8_t ink[3];              /* accent RGB for simulator chrome */
    const char *knob[4];         /* K1 Blue, K2 Green, K3 White, K4 Orange */
    const char *algo[NALGO];
    InstParams def;
    f32 gain;
    void (*block)(const Blk *b);
    void (*note)(Voice *v, const Blk *b);
    void (*render)(Voice *v, const Blk *b, f32 *out_l, f32 *out_r, int n);
    void (*post)(const Blk *b, f32 *l, f32 *r, int n);
    void (*draw)(const Vis *vis);
    uint8_t mono;                /* 1: monophonic legato priority (MONO) */
} InstDef;

extern const InstDef inst_fm4, inst_electric, inst_stack, inst_analog, inst_shaper;
extern const InstDef inst_wire, inst_haze, inst_mono, inst_kit, inst_perc, inst_wave, inst_chip, inst_cycle;
extern const InstDef inst_skins, inst_wind;
#define WIRE_ROW 2048u
extern int16_t wire_rows[NVOICE][WIRE_ROW]; /* a voice's delay row (core/inst_wire.c, in the pool): WIRE's strings and
                                             * WIND's bores, the voice's own (v->idx), so the two cores never share one */
f32 perc_mode_ratio(int algo, int m);    /* PERC's mode table (tests/perc.c) */
#ifndef H1_DEVICE
void perc_test_modes(int n);             /* tests/perc.c: PERC with only its first n modes */
void fx_test_no_sleep(int on);           /* tests/sleep.c: DELAY, SHIFT, CHORUS and TANK never asleep */
uint32_t fx_test_slept(int fx);          /* tests/sleep.c: the blocks an effect has slept */
void wire_test_whole_row(int on);        /* tests/sleep.c: WIRE clears its whole row on every note */
#endif
/* WIND's tables (core/inst_wind.c) and its host hooks, for tests/wind.c, tests/sleep.c and tools/wind_*.c */
#define WCAL_N 29                        /* the tuning table's points a row: sounding MIDI 24, 27 .. 108 */
#define SAX_N 46                         /* the saxes' bands: a row, from each sax's lowest note */
extern const int16_t wind_cal[NALGO][WCAL_N];
#ifndef H1_DEVICE
int wind_test_octave(int algo);          /* an algorithm's octave from the key */
f32 wind_test_sounding(int algo, int key);   /* the pitch a key sounds, folded into the model's range */
void wind_test_range(int algo, int *lo, int *hi);   /* the model's range, sounding MIDI */
void wind_test_whole_row(int on);        /* every fresh note clears its whole row */
void wind_test_cal(const int16_t *t);    /* play this tuning table instead of the core's (tools/wind_tune.c) */
void wind_test_sax_m(f32 m);             /* a sax's pressure over its onset, forced (tools/wind_sax.c; 0: off) */
#endif
extern const InstDef *const insts[];

/* ---- pages ---------------------------------------------------------------------------- */
enum { PG_HOME = 0, PG_FX, PG_MIX, PG_ENV, PG_LFO, PG_GLO, PG_ARP, PG_SEQ, PG_CHORD, NPAGE };
enum { PK_PCT, PK_ENUM, PK_INT };

typedef struct ParamDef {
    const char *name;
    uint8_t kind;
    uint8_t max, min;
    int8_t show_off;
    const char *const *opts;
} ParamDef;

typedef struct PageDef {
    const char *title;
    ParamDef p[4];
} PageDef;

extern const PageDef pages[NPAGE];
const ParamDef *page_param(int page, int i);
uint8_t *page_value(int page, int i);
int ui_subpage(void);
uint8_t ui_suggest(void);                /* SUGGEST's pads after the pad in hand: bit p, pad p (0: none) */
const char *ui_lane_head(void);          /* the deck's header key while the tape plays over a lane ("D MAJ . IV"), else "" */

/* ---- engine (synth.c) ----------------------------------------------------------------- */
enum {
    EV_NOTE_ON = 1, EV_NOTE_OFF, EV_PANIC, EV_INST, EV_UNLATCH,
    EV_REC, EV_PLAY, EV_CLEAR,
    EV_STEP_MOVE, EV_STEP_REST, EV_SEQ_MODE,
    EV_TRACK,                    /* switch active tape track 0..3 */
    EV_CUT,                     /* cut the active track's loop slice to the clipboard */
    EV_PASTE,                     /* drop clipboard onto active track at current bar */
    EV_AUTOMATION,               /* record knob automation during tape rec/dub */
    EV_RIFF_REC,              /* toggle riff step capture */
    EV_RIFF_CLEAR,            /* clear riff sequence */
    EV_RIFF_REST,             /* add rest to riff sequence */
    EV_SNAP_SAVE,                /* save patch to snapshot 0..7 */
    EV_SNAP_LOAD,                /* load patch from snapshot 0..7 */
    EV_SNAP_CLEAR,               /* empty snapshot 0..7 (SAVE + REC + its key) */
    EV_MIDI_OFF,                 /* MIDI's all notes off (CC 123): the notes MIDI plays end, the tape plays on */
    EV_PUNCH,                    /* a punch 1-8 starts, 0 ends it; bit 23: the tape's (the hand's wins) */
    EV_LANE,                     /* the key lane: a = the bar 0-31, bits 16-17 the field (0 ROOT, 1 SCALE, 2 DEG,
                                  * 3 CHORD), bits 18-22 its value (ROOT 0-11, SCALE 0-7, DEG 0-6, CHORD 0-7 a pad
                                  * and 8 REST; 31: none) (eng_post_lane) */
    EV_PAD_ON, EV_PAD_OFF        /* a chord pad down or up: a = the pad 0-7 */
};
enum { LOOP_EMPTY, LOOP_IDLE, LOOP_ARMED, LOOP_REC, LOOP_PLAY, LOOP_DUB };

typedef struct SeqInfo {
    int mode;                    /* SEQ_TAPE or SEQ_STEP */
    int loop_state;
    f32 loop_pos;                /* 0..1 across total tape */
    f32 loop_in, loop_out;       /* 0..1 loop bracket */
    int playing, write;          /* step mode */
    int nsteps, per_bar, bars;
    int cursor, at;
    int riff_rec, riff_at;
    int clip_count;              /* events cut to the clipboard */
    uint8_t trk_dens[NTRACK][32];/* 32-column visual density map per track for Tape Deck! */
} SeqInfo;

void eng_seq_info(SeqInfo *si);
int seq_bar_ticks(void);
int eng_beat(int e);                     /* 1: the bar's eighth E starts a beat (METER's grouping) */
int seq_grid_ticks(void);
int seq_accent(int tick_in_bar);

void eng_init(uint32_t sample_rate);
void eng_post(int type, int a);
void eng_post_note(int on, int note, int vel, int from_midi);
void eng_post_auto(int knob, int val);
void eng_post_auto_in(int knob, int val);  /* the same, set over MIDI in: on the tape, never sent back out */
void eng_post_lane(int bar, int field, int value);   /* EV_LANE: a lane entry's ROOT, SCALE or DEG (31: none) */
int eng_lane_get(int bar, int field);    /* the entry starting at BAR: its ROOT, SCALE, DEG or CHORD (0-7 a pad, 8
                                          * REST), or -1 for none */
int eng_chord_at(int bar, int *from);    /* the CHORD in force at BAR (-1 none), and the bar that set it (-1) */
int eng_loop_track(int which);           /* the chord loop's CHORDS (0) or BASS (1) track, 0..3, -1 OFF */
int eng_loop_sounding(int *pc, int *type);   /* 1 while a loop chord sounds: its root's pitch class and type */
uint8_t eng_key_at(int bar);             /* the key in force at BAR (GLO's where the lane has none) */
int eng_deg_at(int bar);                 /* the DEG in force at BAR: 0 (I) to 6 */
int eng_punch(void);                     /* the punch playing, 0-8: the hand's if held, else the tape's */
void eng_midi_resync(void);              /* a new listener on MIDI out: Stop and Start at the next loop start */
extern void (*eng_midi_fn)(uint8_t status, uint8_t d1, uint8_t d2);

const uint8_t *eng_loop_blob(uint32_t *size);
int eng_loop_load(const uint8_t *b, uint32_t n);
uint32_t eng_loop_gen(void);
int eng_loop_taking(void);
int eng_loop_quiet(void);
int eng_layer_count(void);
int eng_layer_rec(void);
int eng_loop_used(void);
uint32_t eng_loop_full(void);
void eng_render(int32_t *lr, uint32_t n);
void eng_stems(int16_t *(*get)(uint32_t off, uint32_t *run), uint32_t stride);
void eng_late(int late);
uint32_t eng_saved_n(void);
uint32_t eng_clock_steps(int inst);       /* blocks an engine's own clocks have moved (tests) */
uint32_t eng_shed_count(void);
void eng_stage_clock(uint32_t (*clock)(void));
uint32_t eng_stages(uint32_t out[H1_NSTG]);
void eng_snapshot(Vis *vis);
uint32_t eng_sounding_lo(void);
int eng_chord_last(uint8_t out[CHORD_MAX]);  /* the last chord's notes, low to high; 0: none yet */
int eng_chord_pad(int *pc, int *type);   /* 1: the last chord was a pad's, with its root's pitch class and type */
void eng_pad_get(int pad, ChUser *out);  /* the pad in force: the one a player edited, else the set's (held in range) */
int eng_seq_leds(uint32_t *out, int page_open, int blink);
uint32_t eng_voices(void);
int eng_quiet(void);
uint32_t eng_events_dropped(void);
void eng_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t arg), int (*wait)(void));
int eng_seq_has(int trk);

extern Voice voices[NVOICE];
extern uint32_t eng_rng;
int scale_snap(int note);

/* keymap.c: the scales' notes (bit n = n semitones above the root), and a note moved from one key to another. */
#define KEY_VALID 0x80u
extern const uint16_t SCALE_MASK[8];
uint8_t key_byte(int root, int scale);
int key_root(uint8_t k);
int key_scale(uint8_t k);
int key_map(int note, uint8_t from, uint8_t to);
int key_steps(int note, uint8_t key, int steps);
uint8_t eng_key_glo(void);                      /* GLO's ROOT and SCALE as a key byte (synth.c) */
uint8_t eng_key_play(void);                     /* the key in force at the tape's playhead; GLO's in STEP (synth.c) */
uint8_t eng_key_live(void);                     /* the keys' key: eng_key_play's while the tape plays, else GLO's */
int eng_follows(int trk, int part);             /* KEY on for the track, and not a drum part (synth.c) */
#define INST_KIT 8                              /* the drum engines: their notes never follow the key */
#define INST_SKINS 13

/* chordsets.c: the chord pads' types and sets, a pad's notes and numeral. No engine state: a pure module.
 * set and pad take any int: out of range is set 0, and pad & 7. */
typedef struct ChType { char name[8]; int8_t iv[5]; } ChType;        /* semitones above the root, -1 ends */
typedef struct ChPad { uint8_t off, type; } ChPad;                   /* off: semitones above the key's root, 0..11 */
typedef struct ChSet { uint8_t minor; ChPad pad[8]; } ChSet;
enum { CH_NUM_MAJOR, CH_NUM_MINOR, CH_NUM_BORROWED };
extern const ChType CH_TYPES[NCHTYPE];
extern const ChSet CH_SETS[NCHSET];
extern const char *const CH_SET_NAMES[NCHSET];
int ch_pad_pc(int set, int pad, int root);                           /* the root's pitch class, 0..11 */
int ch_pad_notes(int set, int pad, int root, int octave, int nt[5]); /* root position from C3, ascending: the count */
int ch_pad_numeral(int set, int pad, char out[9]);                   /* CH_NUM_*; out: "I".."VII" or "BORROWED" */
extern const char *const CH_TYPE_NAMES[NCHTYPE + 1];                 /* the types' names, then "MEM" */
const char *ch_type_name(int type);                                  /* "MEM" for CH_MEM and anything past it */
void ch_pad_default(int set, int pad, ChUser *out);                  /* the set's own pad, as a record */
void ch_set_type(ChUser *u, int type);                 /* a type's notes (type < CH_MEM), the root and inv kept in range */
int ch_base(int off, int root, int octave);            /* the note a record's iv count from: its root from C3 */
int ch_user_notes(const ChUser *u, int root, int octave, int nt[CHORD_MAX]);   /* ascending, inverted: the count */
int ch_numeral(int minor, const ChUser *u, char out[9]);             /* as ch_pad_numeral, of a record */
/* note: n notes (1..CHORD_MAX), ascending, no repeats, as a record that plays them in this key and octave: named by
 * the first note that is a type's root, lowest first; else CH_MEM on the lowest */
void ch_capture(const uint8_t *note, int n, int root, int octave, ChUser *out);
int ch_centre(const int *nt, int n, int octave);       /* where a chord sits: its mean note in 16ths, the octave off */
int ch_smooth(int *nt, int n, int last, int octave);   /* nt (root position, ascending) voiced nearest `last` (a
                                                        * centre; < 0: as it is): returns the new centre */

/* FX engine (fx.c) */
extern const char *const FX_NAMES[NFX];
extern const char *const FX_KNOBS[NFX][4];
extern const uint8_t FX_DEFAULTS[NFX][4];
void fx_init(f32 sr);
void fx_reset(void);
void fx_send_block(const f32 *sl, const f32 *sr, f32 *dl, f32 *dr, int fx_type, const uint8_t p[4], f32 bpm, int fx_on);
void fx_master_block(f32 *l, f32 *r, const uint8_t master[4], int trick, f32 bpm);
void fx_punch_restart(void);                                             /* a punch started: the effects begin again */
void fx_punch_block(f32 *l, f32 *r, int punch, f32 bpm, f32 phase16);   /* punches 5-8, after TRICK */
void fx_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t arg), int (*wait)(void));

/* UI (ui.c) */
void ui_init(void);
void ui_state_changed(void);               /* the state counts as changed: saved as a knob turned is */
void ui_frame(uint32_t now_ms);
int ui_page(void);
