/* A22 - WIND: blown instruments, physically modelled (saxophone, clarinet, flute).
 *
 * The models are the Synthesis ToolKit's Saxofony, Clarinet and Flute by Perry R. Cook and Gary P. Scavone, ported to
 * A22's C from their tick() functions with their maths unchanged (docs/SPIKE-wind-engine.md):
 *   SAX    a "blowed string": a reed table between two delay lines, blown at a point along the bore
 *   CLARI  a reed table and a one-zero loss filter on one delay line (the bore and back)
 *   FLUTE  a jet table and a delay line for the jet, a bore line with a one-pole loss filter, a DC blocker
 * On top of STK: breath noise riding on the breath, a vibrato that comes in a quarter second after the note, a tone
 * low-pass, and a tuning table per algorithm (STK's sax is a sample flat, its flute up to 30 cents off). The knobs only
 * reach where the models play: STK's controls go past where they sound at all (the spike's scans).
 *
 * Memory: no RAM of its own. A voice's delay lines live in WIRE's row for that voice (wire_rows, 2,048 int16 a voice):
 * a voice plays one engine at a time, synth.c zeroes a voice whose engine changes, and a note clears what it can read
 * before it reads it, as WIRE's do. Two-line models split the row into two rings of 1,024; a note too low for its ring
 * plays an octave up. A voice taken over while it still sounds the same model (a stolen one) keeps its bore ringing.
 *
 *   K1 (BLUE)   BREATH   blowing pressure, turbulence in the bore, and the air heard
 *   K2 (GREEN)  REED     reed stiffness (SAX, CLARI); FLUTE: a puff of air at the start of a note
 *   K3 (WHITE)  VIBRATO  the delayed vibrato's depth (the saxes' on the pitch, the others' on the breath)
 *   K4 (ORANGE) TONE     a low-pass after the bore (opened by the mod envelope)
 *
 * The Synthesis ToolKit in C++ (STK), Copyright (c) 1995-2023 Perry R. Cook and Gary P. Scavone.
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
 * persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice
 * and this permission notice shall be included in all copies or substantial portions of the Software. Any person
 * wishing to distribute modifications to the Software is asked to send the modifications to the original developer so
 * that they can be incorporated into the canonical version. This is, however, not a binding provision of this license.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE. */
#include "internal.h"
#include "dsp.h"

#define WHALF (WIRE_ROW / 2u)
#define WMASK (WIRE_ROW - 1u)
#define HMASK (WHALF - 1u)
#define WSC 4096.0f                      /* pressure to int16: +-8 full scale */
#define WISC (1.0f / 4096.0f)

enum { K_SAX = 0, K_CLARI, K_FLUTE };

typedef struct WAlgo {
    uint8_t kind;
    int8_t oct;                          /* octaves from the key */
    f32 shape;                           /* SAX: where along the bore it is blown; CLARI: the reed table's offset */
    f32 air;                             /* the breath heard */
    f32 vib;                             /* the vibrato's depth at VIBRATO 100 */
    f32 gain;
    f32 rlo, rhi;                        /* REED's window, on STK's stiffness control (0..1): where the reed plays the
                                          * note itself at any breath and velocity (tests/wind.c holds it) */
    uint8_t lo, hi;                      /* the notes the model plays in its own register (sounding MIDI): a note
                                          * outside plays an octave in, as an instrument's range ends */
} WAlgo;

static const WAlgo WA[NALGO] = {
    /* 0 ALTO    */ {K_SAX,    0, 0.20f, 2.5f, 1.0f, 1.10f, 0.45f, 0.55f, 49, 75},
    /* 1 TENOR   */ {K_SAX,   -1, 0.20f, 3.0f, 0.9f, 1.10f, 0.45f, 0.55f, 41, 74},
    /* 2 SOPRANO */ {K_SAX,    0, 0.30f, 2.0f, 1.0f, 1.00f, 0.45f, 0.55f, 52, 78},
    /* 3 CLARI   */ {K_CLARI,  0, 0.70f, 0.8f, 0.7f, 0.80f, 0.20f, 0.55f, 24, 108},
    /* 4 BASS-CL */ {K_CLARI, -1, 0.70f, 1.0f, 0.5f, 0.80f, 0.20f, 0.55f, 24, 108},
    /* 5 OBOE    */ {K_CLARI,  1, 0.65f, 0.7f, 1.0f, 0.90f, 0.20f, 0.45f, 58, 96},
    /* 6 FLUTE   */ {K_FLUTE,  1, 0.00f, 1.0f, 1.0f, 1.60f, 0.00f, 0.00f, 59, 96},
    /* 7 PAN     */ {K_FLUTE,  1, 0.00f, 2.4f, 0.3f, 1.60f, 0.00f, 0.00f, 59, 96},
};

/* Tuning: tenths of a cent each algorithm's delay is lengthened by, at the sounding pitch MIDI 24, 27 .. 108,
 * interpolated between (fitted by tools/wind_tune.c, held by tests/wind.c) */
#define WCAL_STEP 3
const int16_t wind_cal[NALGO][WCAL_N] = {
    /* ALTO    */ {13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 14, 13, 15, 13, 15, -17, -18, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23},
    /* TENOR   */ {7, 7, 7, 7, 7, 7, 7, 10, 11, 11, 12, 12, 14, 11, 7, -19, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20},
    /* SOPRANO */ {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 3, 2, 7, 2, -8, -15, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26},
    /* CLARI   */ {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 1, 0, -1, -2, 1, 0, 0, 3, 1, 3, 4, 2, -9, -19, -33},
    /* BASS-CL */ {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 1, 1, 0, -1, -2, 1, 0, -1, 3, 1, 3, 4, 2, -9, -19, -33},
    /* OBOE    */ {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 1, 0, -1, -2, 1, 0, 0, 4, 1, 3, 5, 5, 5, 5, 5},
    /* FLUTE   */ {116, 116, 116, 116, 116, 116, 116, 116, 116, 116, 116, 116, 116, 120, 131, 143, 156, 168, 186, 207, 231, 261, 296, 338, 389, 389, 389, 389, 389},
    /* PAN     */ {113, 113, 113, 113, 113, 113, 113, 113, 113, 113, 113, 113, 113, 120, 131, 144, 157, 168, 188, 206, 228, 259, 293, 330, 385, 385, 385, 385, 385},
};

/* Each sax's band, semitone by semitone from its range's bottom: the pressure over onset (1 + n / 500) where it plays
 * the note itself, the lowest and the highest (fitted by tools/wind_sax.c, held by tests/wind.c) */
static const uint8_t SAX_BAND[3][SAX_N][2] = {
    {   /* ALTO, MIDI 49 up */
        {90, 120}, {90, 120}, {100, 125}, {95, 120}, {75, 115}, {75, 115}, {75, 115}, {55, 80},
        {60, 80}, {55, 70}, {50, 70}, {55, 75}, {50, 70}, {65, 70}, {50, 70}, {60, 70},
        {25, 25}, {50, 50}, {40, 60}, {50, 65}, {25, 45}, {20, 20}, {20, 35}, {25, 25},
        {15, 20}, {10, 20}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15},
        {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15},
        {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15},
    },
    {   /* TENOR, MIDI 41 up */
        {40, 80}, {40, 80}, {40, 75}, {40, 80}, {50, 100}, {65, 110}, {70, 110}, {75, 115},
        {90, 120}, {90, 120}, {100, 125}, {100, 125}, {85, 115}, {90, 120}, {75, 115}, {60, 80},
        {60, 75}, {55, 70}, {50, 70}, {55, 75}, {50, 70}, {65, 75}, {50, 70}, {15, 20},
        {20, 25}, {45, 45}, {25, 50}, {50, 65}, {45, 50}, {20, 20}, {25, 30}, {20, 35},
        {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15},
        {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15},
    },
    {   /* SOPRANO, MIDI 52 up */
        {50, 100}, {50, 100}, {50, 100}, {55, 100}, {50, 100}, {50, 100}, {50, 100}, {50, 100},
        {55, 100}, {65, 105}, {65, 105}, {65, 105}, {75, 115}, {90, 115}, {125, 135}, {10, 15},
        {10, 10}, {15, 20}, {95, 125}, {95, 120}, {100, 125}, {100, 125}, {115, 130}, {95, 120},
        {90, 120}, {95, 125}, {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115},
        {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115},
        {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115}, {75, 115},
    },
};

static struct {
    int algo;
    f32 breath, reed, vib, tone;
} W;

#ifndef H1_DEVICE
int wind_test_octave(int algo) { return WA[algo & 7].oct; }   /* (tools/wind_tune.c, tests/wind.c) */
static f32 in_range(const WAlgo *a, f32 pitch);
f32 wind_test_sounding(int algo, int key)                     /* (the pitch a key sounds, its range's fold made) */
{
    return in_range(&WA[algo & 7], (f32)(key + 12 * WA[algo & 7].oct));
}
void wind_test_range(int algo, int *lo, int *hi) { *lo = WA[algo & 7].lo; *hi = WA[algo & 7].hi; }
#endif

static void wind_block(const Blk *b)
{
    W.algo   = b->algo & 7;
    W.breath = b->k[0];
    W.reed   = b->k[1];
    W.vib    = b->k[2];
    W.tone   = b->k[3];
}

#ifdef H1_DEVICE
#define CAL(algo) wind_cal[(algo) & 7]
#else
static const int16_t *wind_cal_use;
void wind_test_cal(const int16_t *t) { wind_cal_use = t; }   /* (tools/wind_tune.c: a table being fitted) */
#define CAL(algo) (wind_cal_use ? wind_cal_use + ((algo) & 7) * WCAL_N : wind_cal[(algo) & 7])
#endif

static f32 cal_at(int algo, f32 note)
{
    f32 x = clampf((note - 24.0f) * (1.0f / (f32)WCAL_STEP), 0.0f, (f32)(WCAL_N - 1) - 0.001f);
    int i = (int)x;
    const int16_t *c = CAL(algo);
    f32 cents = ((f32)c[i] + (f32)(c[i + 1] - c[i]) * (x - (f32)i)) * 0.1f;
    return exp2fx(cents * (1.0f / 1200.0f));
}

/* atan(y / x) for x > 0, within about 0.005 rad: enough for a filter's phase delay (no libm on the FM-1) */
static f32 atan_q(f32 y, f32 x)
{
    f32 z = y / x, a = absf(z), r;
    r = a <= 1.0f ? a / (1.0f + 0.28f * a * a) : 1.5707963f - a / (a * a + 0.28f);
    return z < 0.0f ? -r : r;
}

#define FL_POLE 0.6f                     /* the flute's loss filter, STK's at 44.1 kHz */
#define FL_JET 0.33f                     /* the jet's length against the bore's: it moves the pitch, so it is fixed */

/* A note outside the model's range plays an octave in (sounding MIDI) */
static f32 in_range(const WAlgo *a, f32 pitch)
{
    pitch = clampf(pitch, 0.0f, 127.0f);         /* (so the folds below end) */
    while (pitch < (f32)a->lo - 0.5f) pitch += 12.0f;   /* (half a semitone either side: the bottom note bent or
                                                          * tuned a little flat stays where it is) */
    while (pitch > (f32)a->hi + 0.5f) pitch -= 12.0f;
    return pitch;
}

/* The sax plays its own register only just over the pressure where it starts to sound, and that pressure follows
 * the reed's stiffness, not the pitch (the spike's scans, 0.30 to 0.70 of STK's stiffness) */
static const f32 SAX_ONSET[5] = {0.765f, 0.650f, 0.563f, 0.498f, 0.445f};
static f32 sax_onset(f32 r)
{
    f32 x = clampf((r - 0.3f) * 10.0f, 0.0f, 3.999f);
    int i = (int)x;
    return SAX_ONSET[i] + (SAX_ONSET[i + 1] - SAX_ONSET[i]) * (x - (f32)i);
}

/* The pressure over the sax's onset: within its band at the pitch, BREATH and the velocity moving it from bottom to top */
#ifdef H1_DEVICE
#define sax_m_force 0.0f
#else
static f32 sax_m_force;
void wind_test_sax_m(f32 m) { sax_m_force = m; }              /* (tools/wind_sax.c: a pressure over onset, forced) */
#endif
static f32 sax_m(int algo, const WAlgo *a, f32 pitch, f32 blow)
{
    int i;
    if (sax_m_force > 0.0f) return sax_m_force;
    /* (SAX_BAND[algo]: the saxes are algorithms 0 to 2, ALTO, TENOR and SOPRANO; only K_SAX comes here) */
    /* (the nearest semitone's band, not a blend: two neighbours' bands can lie apart, with the octave between them) */
    i = iclamp((int)(in_range(a, pitch) - (f32)a->lo + 0.5f), 0, SAX_N - 1);
    return 1.0f + ((f32)SAX_BAND[algo][i][0] + (f32)(SAX_BAND[algo][i][1] - SAX_BAND[algo][i][0]) * blow) * (1.0f / 500.0f);
}

/* The delay lines' lengths for a pitch already in the range: d[0] (SAX the first line, CLARI the bore, FLUTE the bore)
 * and d[1] (SAX the second line, FLUTE the jet), each folded an octave up while too long for its ring. */
static void wind_lines(const WAlgo *a, int algo, f32 pitch, f32 sr, f32 d[2])
{
    f32 f, D, cal;
    f = clampf(mtof(pitch), 16.0f, 5000.0f);
    cal = cal_at(algo, pitch);
    switch (a->kind) {
    case K_SAX:
        D = (sr / f - 1.5f) * cal;                        /* (the one-zero loss filter: half a sample, and one more) */
        while ((1.0f - a->shape) * D > (f32)(WHALF - 4u)) D *= 0.5f;
        d[0] = (1.0f - a->shape) * D;
        d[1] = a->shape * D;
        break;
    case K_CLARI:
        D = (sr / f * 0.5f - 1.5f) * cal;
        while (D > (f32)(WIRE_ROW - 4u)) D *= 0.5f;
        d[0] = D;
        d[1] = 0.0f;
        break;
    default: {
        f32 fl = f * 0.66666f, t = fl / sr;                /* (it overblows: the bore is tuned a fifth down) */
        f32 pd = atan_q(FL_POLE * tsin(t), 1.0f - FL_POLE * tcos(t)) / (H1_TAU * t);
        D = (sr / fl - pd - 1.0f) * cal;
        while (D > (f32)(WHALF - 4u)) D *= 0.5f;
        d[0] = D;
        d[1] = D * FL_JET;
        break;
    }
    }
}

/* Reads only reach behind where a note starts writing, at the lowest pitch it can reach while it sounds (a glide's
 * start, the LFO on pitch and the tune, and for the tape's notes its speed turned from 2X to 0.5X), so a note clears
 * only that much of its rings (WIRE's rule, 0.6.0's J2). */
#ifdef H1_DEVICE
#define wind_whole_row 0
#else
static int wind_whole_row;
void wind_test_whole_row(int on) { wind_whole_row = on; }   /* (tests/wind.c: every fresh note clears all 2,048) */
#endif
static void wind_clear(int16_t *row, const Voice *v, const Blk *b, const WAlgo *a, int algo)
{
    f32 low = minf(v->pitch, v->target) + (f32)(a->oct * 12) + b->bend - (v->seq ? 29.0f : 5.0f), d[2];
    uint32_t r0, r1, ring = a->kind == K_CLARI ? WIRE_ROW : WHALF, i;
    /* (the longest lines it can play: at the lowest pitch it reaches, or, as a note over the range folds down an
     * octave, at the range's top less an octave; never under the range's bottom, which folds up) */
    wind_lines(a, algo, maxf((f32)a->lo - 1.0f, minf(low, (f32)a->hi - 11.5f)), b->sr, d);   /* (- 1: the fold's half
                                                                     * semitone and a sax's vibrato under it) */
    r0 = (uint32_t)(d[0] * 1.03f) + 8u;
    r1 = (uint32_t)(d[1] * 1.03f) + 8u;
    if (r0 > ring || wind_whole_row) r0 = ring;
    if (r1 > WHALF || wind_whole_row) r1 = WHALF;
    for (i = ring - r0; i < ring; i++) row[i] = 0;             /* (behind 0, where the first ring starts writing) */
    if (a->kind != K_CLARI)
        for (i = WIRE_ROW - r1; i < WIRE_ROW; i++) row[i] = 0; /* (and the second's) */
}

static void wind_note(Voice *v, const Blk *b)
{
    const WAlgo *a = &WA[W.algo];
    int16_t *row = wire_rows[v->idx & 7];
    int i;
    if (!v->u[0]) v->u[0] = 0x3A51D001u + (uint32_t)v->idx * 7919u;
    /* A fresh voice, or one that played another model: its rings and state start clean. A voice still sounding this
     * model (a slur, or a note stolen) keeps its bore as it is, once its note has written the whole row; before that,
     * past the old note's reach lies what was there before it, so it starts clean too. (u[1]: the samples written
     * since the clear; u[2]: the model it played, plus 1; 0 for none.) */
    if (v->env < 0.001f || v->u[2] != (uint32_t)a->kind + 1u || v->u[1] < WIRE_ROW) {
        wind_clear(row, v, b, a, W.algo);
        for (i = 0; i < 16; i++) v->s[i] = 0.0f;
        v->u[1] = 0;
        v->u[2] = (uint32_t)a->kind + 1u;
        v->ph[0] = v->r1;
    }
}

static inline f32 rd(const int16_t *ring, uint32_t mask, uint32_t wp, f32 d)
{
    uint32_t di = (uint32_t)(int)d;
    f32 fr = d - (f32)di;
    f32 x = (f32)ring[(wp - di) & mask], y = (f32)ring[(wp - di - 1u) & mask];
    return (x + (y - x) * fr) * WISC;
}
static inline void wr(int16_t *ring, uint32_t mask, uint32_t wp, f32 x)
{
    ring[wp & mask] = (int16_t)(int)clampf(x * WSC, -32767.0f, 32767.0f);
}
static inline f32 reed_t(f32 off, f32 slope, f32 x) { return clampf(off + slope * x, -1.0f, 1.0f); }
static inline f32 jet_t(f32 x) { return clampf(x * (x * x - 1.0f), -1.0f, 1.0f); }

static void wind_render(Voice *v, const Blk *b, f32 *out_l, f32 *out_r, int n)
{
    const WAlgo *a = &WA[W.algo];
    int16_t *row = wire_rows[v->idx & 7], *ra = row, *rb = row + WHALF;
    int kind = a->kind, i;
    f32 vel = lerpf(0.75f, 0.35f + 0.65f * v->vel_f, b->vel_sens);
    f32 pitch = v->pitch + b->bend + (f32)(a->oct * 12), d[2];
    f32 vib_g = 0.22f * a->vib * W.vib * smooth01((v->age - 0.25f) * 2.0f);
    f32 vib_dt = (5.0f + 0.6f * v->r2) * b->isr;
    f32 noise_g = 0.04f + 0.32f * W.breath;              /* (the turbulence in the bore: the reeds take a sixth of
                                                          * it, more tips the clarinet into its twelfth at A4 to C#5) */
    f32 air_g = 0.05f * a->air * W.breath * W.breath;
    f32 bright = sat(W.tone + 0.35f * b->menv_amt * v->menv);
    f32 tone_c = 0.08f + 0.85f * bright * bright;
    f32 chiff = kind == K_FLUTE ? 0.7f * W.reed * exp2fx(-v->age * 40.0f) : 0.0f;   /* (more kicks a low note up) */
    f32 breath = v->s[5], target, rate, slope = 0.0f, off = 0.7f, blow, low_soft;
    f32 s0 = v->s[0], dcx = v->s[1], dcy = v->s[2], tone = v->s[6], air_x = v->s[7], air_y = v->s[8];
    f32 vph = v->ph[0];
    uint32_t wp = v->u[1], rng = v->u[0];

    /* a sax's vibrato is the player's jaw: the pitch, a fifth of a semitone at VIBRATO 100 (on the breath it would push
     * the sax out of the narrow band where it plays the note itself) */
    wind_lines(a, W.algo, in_range(a, pitch) + (kind == K_SAX ? 0.9f * vib_g * tsin(v->ph[0]) : 0.0f), b->sr, d);
    /* (the note into the range first, the vibrato after: at the range's bottom, its dips must not fold up an octave) */
    /* the breath: STK's linear ramps (startBlowing / stopBlowing), to a pressure set by BREATH and the velocity, kept
     * where the model plays the note itself (the spike's scans): the flute's between 0.92 and 1.37, the clarinet's
     * between 0.60 and 0.78 (under it the reed buzzes an octave up, over it C#5 jumps to the twelfth), the sax's just
     * over the pressure it starts to sound at */
    blow = 0.55f * W.breath + 0.45f * (vel - 0.35f) * (1.0f / 0.65f);
    low_soft = sat((in_range(a, pitch) - (f32)a->lo) * (1.0f / 9.0f));   /* (a flute's lowest notes: blown gently, */
    chiff *= low_soft;                                                     /* no puff: they jump to the twelfth) */
    low_soft = 0.35f + 0.65f * low_soft;
    if (kind == K_FLUTE)    target = 0.92f + 0.45f * blow * low_soft;
    else if (kind == K_SAX) target = sax_onset(lerpf(a->rlo, a->rhi, W.reed)) * sax_m(W.algo, a, pitch, sat(blow));
    else                    target = 0.60f + 0.18f * blow;
    if (!v->gate) target = 0.0f;
    rate = v->gate ? (kind == K_FLUTE ? 0.018f : 0.0045f) : 0.004f;   /* (not by velocity: a slow onset at a soft
                                                                     * touch passed through pressures that settle
                                                                     * an octave or a twelfth up) */
    if (kind == K_SAX) {
        slope = 0.1f + 0.4f * lerpf(a->rlo, a->rhi, W.reed);         /* (STK's stiffness, over REED's window) */
    } else if (kind == K_CLARI) {
        slope = -0.44f + 0.26f * lerpf(a->rlo, a->rhi, W.reed);
        off = a->shape;
    }

    {
        f32 a_gain = a->gain, d0_1 = d[0] + 1.0f, d1_ = d[1];
        f32 fl_nz = noise_g * 0.6f + chiff, fl_vb = vib_g * 0.6f;

        for (i = 0; i < n; i++) {
            f32 nz = noise_s(&rng), vb, bp, out;
            breath += clampf(target - breath, -rate, rate);
            vph += vib_dt;
            if (vph >= 1.0f) vph -= 1.0f;
            vb = (kind != K_SAX) ? tsin(vph) : 0.0f;
            switch (kind) {
            case K_SAX: {
                f32 x0, x1, temp, pd;
                bp = breath + breath * noise_g * 0.15f * nz;
                x0 = rd(ra, HMASK, wp, d0_1);
                temp = -0.95f * (0.5f * x0 + 0.5f * s0);
                s0 = x0;
                x1 = rd(rb, HMASK, wp, d1_);
                out = temp - x1;
                pd = bp - out;
                wr(rb, HMASK, wp, temp);
                wr(ra, HMASK, wp, bp - pd * reed_t(off, slope, pd) - temp);
                out *= 0.3f;
                break;
            }
            case K_CLARI: {
                f32 x, pd;
                bp = breath + breath * noise_g * 0.15f * nz + breath * vib_g * vb;
                x = rd(row, WMASK, wp, d0_1);
                pd = -0.95f * (0.5f * x + 0.5f * s0) - bp;
                s0 = x;
                wr(row, WMASK, wp, bp + pd * reed_t(off, slope, pd));
                out = x;
                break;
            }
            default: {
                f32 x, temp, pd, j;
                bp = breath + breath * (fl_nz * nz + fl_vb * vb);
                x = rd(ra, HMASK, wp, d0_1);
                s0 = (1.0f - FL_POLE) * x + FL_POLE * s0;
                temp = -s0;
                pd = bp - 0.5f * temp;
                wr(rb, HMASK, wp, pd);
                j = jet_t(rd(rb, HMASK, wp, d1_));
                dcy = j - dcx + 0.99f * dcy;                 /* (the DC blocker after the jet: STK, 2020) */
                dcx = j;
                wr(ra, HMASK, wp, dcy + 0.5f * temp);
                out = 0.3f * x;
                break;
            }
            }
            wp++;
            /* the air: the noise high-passed, riding on the breath */
            air_y = 0.7f * (air_y + nz - air_x);
            air_x = nz;
            out = out * a_gain + air_g * breath * air_y;
            tone += tone_c * (out - tone);
            out_l[i] = tone;
            out_r[i] = tone;
        }
    }
    v->s[0] = s0; v->s[1] = dcx; v->s[2] = dcy; v->s[5] = breath; v->s[6] = tone; v->s[7] = air_x; v->s[8] = air_y;
    v->ph[0] = vph;
    v->u[0] = rng;
    v->u[1] = wp;
}

/* ---- picture: the instrument's bore, a standing wave in it, the breath going in and the bell glowing ---------- */
static f32 wd_lev, wd_hit, wd_t, wd_puff;   /* (wd_t wraps at 10 s: whole turns of 5.5 and 2.2 a second) */
static uint32_t wd_seen;
static f32 wd_pitch = 60.0f;

/* each model's bore as a path across the screen: mouthpiece first, bell last */
static const f32 WPATH[3][2 * 6] = {
    {52, 58, 78, 70, 98, 132, 120, 178, 160, 176, 182, 128},     /* SAX: neck, body, the U, the bell up */
    {34, 72, 66, 89, 98, 106, 130, 123, 162, 140, 196, 158},     /* CLARI: straight, down to the bell */
    {28, 112, 64, 112, 100, 112, 136, 112, 172, 112, 212, 112},  /* FLUTE: level, blown across */
};

static void wd_at(const f32 *p, f32 u, f32 *x, f32 *y, f32 *nx, f32 *ny)
{
    f32 s = clampf(u, 0.0f, 0.9999f) * 5.0f, dx, dy, l;
    int i = (int)s;
    f32 t = s - (f32)i;
    dx = p[2 * i + 2] - p[2 * i];
    dy = p[2 * i + 3] - p[2 * i + 1];
    *x = p[2 * i] + dx * t;
    *y = p[2 * i + 1] + dy * t;
    l = sqrtfx(dx * dx + dy * dy);
    l = l > 0.001f ? 1.0f / l : 0.0f;
    *nx = -dy * l;
    *ny = dx * l;
}

static void wind_draw(const Vis *vis)
{
    int algo = vis->algo & 7, kind = WA[algo].kind, i;
    const f32 *p = WPATH[kind];
    f32 dt = vis->dt, br = vis->k[0], reed = vis->k[1], vib = vis->k[2], tone = vis->k[3];
    f32 xy[2 * 40], x, y, nx, ny, bx = p[10], by = p[11];
    f32 width = kind == K_SAX ? 11.0f : (kind == K_CLARI ? 8.0f : 6.0f);
    f32 nodes;

    if (vis->fresh) { wd_seen = vis->notes; wd_lev = 0.0f; wd_hit = 0.0f; }
    if (vis->notes != wd_seen) { wd_seen = vis->notes; wd_hit = 1.0f; wd_pitch = vis->last_pitch; }
    wd_hit = maxf(0.0f, wd_hit - dt * 3.0f);
    wd_lev += (minf(1.0f, vis->level * 3.6f) - wd_lev) * minf(1.0f, dt * 14.0f);
    wd_t += dt;
    if (wd_t >= 10.0f) wd_t -= 10.0f;
    wd_puff = fractf(wd_puff + dt * (0.8f + 1.4f * br));

    /* the bell (K4 TONE): a glow that opens with the tone and the sound */
    g_color(GC_ORANGE);
    g_glow(bx, by, 16.0f + 26.0f * tone + 14.0f * wd_lev, 0.18f + 0.30f * tone * (0.4f + 0.6f * wd_lev));
    g_ring(bx, by, 7.0f + 6.0f * tone, 1.6f, 0.45f + 0.4f * wd_lev);

    /* the bore: its walls, a pale tube */
    g_color(GC_SLATE);
    for (i = 0; i < 6; i++) { xy[2 * i] = p[2 * i]; xy[2 * i + 1] = p[2 * i + 1]; }
    g_poly(xy, 6, 0, width * 2.0f, 0.22f);
    if (kind != K_FLUTE) {                       /* (the reeds' bell flares out) */
        f32 q[8], ux, uy, il;
        ux = bx - p[8];
        uy = by - p[9];
        il = 1.0f / maxf(0.001f, sqrtfx(ux * ux + uy * uy));
        ux *= il;
        uy *= il;
        q[0] = p[8] - uy * width; q[1] = p[9] + ux * width;
        q[2] = bx - uy * width * 1.9f + ux * 4.0f; q[3] = by + ux * width * 1.9f + uy * 4.0f;
        q[4] = bx + uy * width * 1.9f + ux * 4.0f; q[5] = by - ux * width * 1.9f + uy * 4.0f;
        q[6] = p[8] + uy * width; q[7] = p[9] - ux * width;
        g_fill(q, 4, 0.22f);
    }
    g_color(GC_WHITE);
    g_poly(xy, 6, 0, 1.2f, 0.35f);

    /* the tone holes: closed (filled) for the lower notes of the octave, open for the higher */
    {
        int closed = 6 - (((int)(wd_pitch + 0.5f) % 12 + 12) % 12) / 2;
        for (i = 0; i < 6; i++) {
            wd_at(p, 0.30f + 0.09f * (f32)i, &x, &y, &nx, &ny);
            x += nx * (width + 3.0f);
            y += ny * (width + 3.0f);
            g_color(GC_GOLD);
            if (i < closed) g_disc(x, y, 2.6f, 0.75f);
            else g_ring(x, y, 2.8f, 1.0f, 0.55f);
        }
    }

    /* the standing wave inside (K3 VIBRATO wobbles it): more nodes for higher notes */
    nodes = 1.0f + clampf((wd_pitch - 36.0f) * (1.0f / 12.0f), 0.0f, 5.0f);
    {
        f32 amp = (width - 2.0f) * (0.15f + 0.85f * wd_lev) * (1.0f + 0.35f * vib * sin_turns(wd_t * 5.5f));
        f32 ph = wd_t * 2.2f;
        for (i = 0; i < 40; i++) {
            f32 u = (f32)i * (1.0f / 39.0f), w;
            wd_at(p, u, &x, &y, &nx, &ny);
            w = sin_turns(u * nodes * 0.5f) * sin_turns(ph) * amp;
            xy[2 * i] = x + nx * w;
            xy[2 * i + 1] = y + ny * w;
        }
        g_color(GC_WHITE);
        g_poly(xy, 40, 0, 1.5f + 1.2f * wd_hit, 0.45f + 0.5f * wd_lev);
    }

    /* the mouthpiece (K2 REED): a reed that lifts with its stiffness; the flute's lip plate puffs */
    g_color(GC_GREEN);
    if (kind == K_FLUTE) {
        g_ring(p[2] - 8.0f, p[3] - 4.0f, 4.0f + 5.0f * reed * wd_hit, 1.4f, 0.4f + 0.5f * wd_hit);
        g_disc(p[2] - 8.0f, p[3], 3.0f, 0.8f);
    } else {
        f32 lift = 3.0f + 9.0f * (1.0f - reed);
        g_line(p[0], p[1], p[0] - 14.0f, p[1] - lift, 2.2f, 0.85f);
    }

    /* the breath (K1 BREATH): puffs flowing into the mouthpiece */
    g_color(GC_BLUE);
    {
        int puffs = 2 + (int)(br * 5.0f);
        f32 sx = kind == K_FLUTE ? p[2] - 8.0f : p[0] - 22.0f, sy = kind == K_FLUTE ? p[3] - 22.0f : p[1] - 8.0f;
        f32 ex = kind == K_FLUTE ? p[2] - 8.0f : p[0], ey = kind == K_FLUTE ? p[3] - 4.0f : p[1];
        for (i = 0; i < puffs; i++) {
            f32 u = fractf(wd_puff + (f32)i / (f32)puffs);
            g_disc(lerpf(sx, ex, u), lerpf(sy, ey, u), 1.2f + 1.6f * br, (1.0f - u) * (0.3f + 0.6f * wd_lev));
        }
    }
    g_color(GC_WHITE);
}

const InstDef inst_wind = {
    "WIND",
    {72, 214, 196},
    {"BREATH", "REED", "VIBRATO", "TONE"},
    {"ALTO", "TENOR", "SOPRANO", "CLARI", "BASS-CL", "OBOE", "FLUTE", "PAN"},
    {
        {45, 50, 40, 60},            /* K1..K4 defaults */
        0,                           /* algo: ALTO */
        {0, 40, 100, 30},            /* Amp ADSR: the breath shapes the note */
        {20, 40, 60, 0},             /* Mod/Filter Env: a little brighter at the start */
        {0, 40, 0, 1},               /* LFO */
        {0, 3, 1, 65},               /* Arp */
        {0, 50, 30}                  /* Mix */
    },
    1.0f,
    wind_block, wind_note, wind_render, 0, wind_draw, 0
};
