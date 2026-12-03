/* WIND, engine 15: STK's wind models (core/inst_wind.c). Run by tests/run_tests.sh.
 *
 *   in tune        every algorithm, keys F2 to G6 every four semitones (-DWIND_STEP=1: every one; the keyboard at
 *                  OCT -1 to +1), at its home knobs, velocities 1, 64 and 127, at velocity 64 with BREATH and REED
 *                  at each end, with VIBRATO at 100 alone and with BREATH at each end, and bent a third of a
 *                  semitone either way (TUNE, a glide, the LFO on pitch): it sounds, in its own
 *                  register (not an octave or a twelfth up), within 5 cents. The saxes play their own register only
 *                  in a narrow band of pressure over where they start to sound: this holds their table (SAX_BAND)
 *                  as well as the tuning
 *   a new model    a voice still sounding one model that plays another starts clean: the same to the bit as a
 *                  fresh voice
 *   taken over     a voice taken over while it still sounds the same model (a stolen one) keeps its bore: its
 *                  new note follows on without the silence a fresh voice starts from
 *   the reach      a fresh note reads only what it cleared, and a voice taken over only what its notes wrote: over a row full of another note's samples, every
 *                  algorithm on keys F1 to G7 (past every range, so folded both ways), the pitch bent 2 semitones
 *                  either way as it plays, the same to the bit as with the whole row cleared
 *   the knobs      TONE brightens, BREATH makes it breathier (less of it periodic), VIBRATO waits a quarter second, then is there
 * (A fresh note clearing only what it can read is held by tests/sleep.c, through the whole engine.) */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include "../core/internal.h"
#include "../core/h1.h"
#include "../tools/wind_pitch.h"

#define WIND 14
#ifndef WIND_STEP
#define WIND_STEP 4                              /* (cc -DWIND_STEP=1: every semitone, a slower run) */
#endif
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)


static void home(int a, float k[4])
{
    uint8_t h[4];
    int i;
    knobs_home(WIND, a, h);
    for (i = 0; i < 4; i++) k[i] = (float)h[i] * 0.01f;
}

/* ---- in tune, in register ---- */

static int tune_row_bent(int a, const float k[4], int vel, float bend, const char *what)
{
    int key, bad = 0, lo, hi;
    wind_test_range(a, &lo, &hi);
    for (key = 41; key <= 91; key += WIND_STEP) {
        double sounding = wind_test_sounding(a, key) + bend;   /* (a key past the range plays an octave in) */
        WindHeard h;
        if (sounding < lo - 0.5 || sounding > hi + 0.5)
            continue;                            /* (bent past the range's end: it folds, as it should) */
        h = wind_hear_bent(a, key, sounding, k, vel, bend);
        if (h.reg != WP_OWN || fabs(h.cents) > 5.0) {
            if (!bad) printf("  %s %s velocity %d:", h1_algo_name(WIND, a), what, vel);
            if (h.reg == WP_OWN) printf(" %d %+.1f", key, h.cents);
            else printf(" %d %s", key, WP_NAME[h.reg]);
            bad++;
        }
    }
    if (bad) printf("\n");
    return bad;
}
static int tune_row(int a, const float k[4], int vel, const char *what) { return tune_row_bent(a, k, vel, 0.0f, what); }

static void in_tune(void)
{
    int a, bad = 0, rows = 0;
    for (a = 0; a < NALGO; a++) {
        float k[4], e[4];
        int i, vel, n = 0;
        home(a, k);
        for (vel = 1; vel <= 127; vel += 63) { n += tune_row(a, k, vel, "home"); rows++; }
        for (i = 0; i < 4; i++) {
            memcpy(e, k, sizeof e);
            e[i >> 1] = (float)(i & 1);
            n += tune_row(a, e, 64, i == 0 ? "BREATH 0" : i == 1 ? "BREATH 100" : i == 2 ? "REED 0" : "REED 100");
            rows++;
        }
        for (i = 0; i < 3; i++) {                    /* VIBRATO 100: it moves the breath, inside the bore */
            memcpy(e, k, sizeof e);
            e[2] = 1.0f;
            if (i) e[0] = (float)(i - 1);
            n += tune_row(a, e, 64, i == 0 ? "VIBRATO 100" : i == 1 ? "VIBRATO 100 BREATH 0" : "VIBRATO 100 BREATH 100");
            rows++;
        }
        n += tune_row_bent(a, k, 64, -0.33f, "bent -1/3");    /* (TUNE, a glide, the LFO on pitch) */
        n += tune_row_bent(a, k, 64, 0.33f, "bent +1/3");
        rows += 2;
        bad += n;
    }
    printf("wind: %d algorithms x %d settings x %d keys: %d out of tune or register\n", NALGO, rows / NALGO,
           50 / WIND_STEP + 1, bad);
    CHECK(bad == 0, "every algorithm in tune and in its register across the keyboard, the velocities and the knobs");
}

/* each range's bottom note bent a little flat (TUNE: -0.02; a glide or the LFO: -0.33): it stays, not an octave up */
static void bottoms(void)
{
    int a, bad = 0;
    for (a = 0; a < NALGO; a++) {
        float k[4];
        int lo, hi, i;
        static const float BEND[2] = {-0.02f, -0.33f};
        home(a, k);
        wind_test_range(a, &lo, &hi);
        for (i = 0; i < 2; i++) {
            WindHeard h = wind_hear_bent(a, lo - 12 * wind_test_octave(a), lo + BEND[i], k, 64, BEND[i]);
            if (h.reg != WP_OWN || fabs(h.cents) > 5.0) {
                printf("  %s bottom (MIDI %d) bent %+.2f: %s %+.1f\n", h1_algo_name(WIND, a), lo, BEND[i], WP_NAME[h.reg], h.cents);
                bad++;
            }
        }
    }
    CHECK(bad == 0, "each range's bottom note bent a little flat stays in its register");
}

/* the knobs' ends at the velocity's ends, with ENV VEL (the velocity's reach) at 0 and 100: the six algorithms that
 * hold there on every key (tools/wind_sweep.c); ALTO and TENOR slip on a few at BREATH 100 (CHANGELOG 1.0.0) */
static void extremes(void)
{
    int a, bad = 0, rows = 0;
    for (a = 2; a < NALGO; a++) {
        float k[4], e[4];
        int i, v, s;
        home(a, k);
        for (s = 0; s < 2; s++)
            for (v = 0; v < 2; v++)
                for (i = 0; i < 4; i++) {
                    memcpy(e, k, sizeof e);
                    e[i >> 1] = (float)(i & 1);
                    wp_vel_sens = (float)s;
                    bad += tune_row(a, e, v ? 127 : 1, s ? (i < 2 ? "ENV VEL 100, BREATH end" : "ENV VEL 100, REED end")
                                                         : (i < 2 ? "ENV VEL 0, BREATH end" : "ENV VEL 0, REED end"));
                    rows++;
                }
    }
    wp_vel_sens = 0.6f;
    printf("wind: SOPRANO to PAN x %d settings at the velocity's ends: %d out of tune or register\n", rows / 6, bad);
    CHECK(bad == 0, "SOPRANO to PAN hold their register with the knobs and the velocity at their ends");
}

/* ---- a voice's notes, straight through the engine's calls ---- */
static Voice vv;
static Blk bk;
static void blk(int a)
{
    float k[4];
    int i;
    home(a, k);
    memset(&bk, 0, sizeof bk);
    for (i = 0; i < 4; i++) bk.k[i] = k[i];
    bk.algo = a;
    bk.sr = 44100.0f;
    bk.isr = 1.0f / 44100.0f;
    bk.vel_sens = 0.6f;
    inst_wind.block(&bk);
}
static void note(Voice *v, int key)
{
    v->stage = 3;
    v->gate = 1;
    v->pitch = v->target = (f32)key;
    v->vel = 100;
    v->vel_f = 100.0f / 127.0f;
    inst_wind.note(v, &bk);
    v->env = 1.0f;
}
static uint32_t play(Voice *v, int blocks, double *rms_first)
{
    float l[CTRL], r[CTRL];
    uint32_t h = 2166136261u;
    double e = 0.0;
    int i, j;
    for (i = 0; i < blocks; i++) {
        inst_wind.render(v, &bk, l, r, CTRL);
        v->age += (f32)CTRL / 44100.0f;
        for (j = 0; j < CTRL; j++) {
            uint32_t bits;
            memcpy(&bits, &l[j], 4);
            h = (h ^ bits) * 16777619u;
            if (i < 8) e += (double)l[j] * l[j];
        }
    }
    if (rms_first) *rms_first = sqrt(e / (8.0 * CTRL));
    return h;
}

static void models(void)
{
    static Voice fresh;
    uint32_t ha, hb;
    double first_slur, first_fresh;

    /* ALTO held, then CLARI on the same voice while it sounds: as a fresh CLARI voice with the same noise */
    memset(&vv, 0, sizeof vv);
    vv.r1 = 0.3f; vv.r2 = 0.6f;
    blk(0); note(&vv, 60); play(&vv, 400, 0);
    blk(3); note(&vv, 64);
    memset(&fresh, 0, sizeof fresh);
    fresh.idx = 1;                                   /* (a row of its own) */
    fresh.r1 = vv.r1; fresh.r2 = vv.r2; fresh.u[0] = vv.u[0];
    note(&fresh, 64);
    fresh.age = vv.age;
    ha = play(&vv, 300, 0);
    hb = play(&fresh, 300, 0);
    CHECK(ha == hb, "a voice that changes model mid-note plays as a fresh one, to the bit");

    /* CLARI held, then another CLARI note on the same voice (as a stolen one): the bore is already ringing */
    memset(&vv, 0, sizeof vv);
    vv.r1 = 0.3f; vv.r2 = 0.6f;
    blk(3); note(&vv, 60); play(&vv, 400, 0);
    note(&vv, 62);
    play(&vv, 8, &first_slur);
    memset(&fresh, 0, sizeof fresh);
    fresh.idx = 1;
    fresh.r1 = 0.3f; fresh.r2 = 0.6f;
    note(&fresh, 62);
    play(&fresh, 8, &first_fresh);
    printf("wind: a voice taken over: its first 6 ms at rms %.3f, a fresh note's at %.3f\n", first_slur, first_fresh);
    CHECK(first_slur > 4.0 * first_fresh + 0.01, "a voice taken over keeps its bore ringing (a fresh note starts from silence)");
}

/* ---- the reach: a fresh note reads only what it cleared ---- */
static uint32_t over_junk(int a, int key, int whole)
{
    float l[CTRL], r[CTRL];
    uint32_t h = 2166136261u, i;
    int b, j;
    for (i = 0; i < WIRE_ROW; i++) wire_rows[2][i] = (int16_t)(((i * 2654435761u) >> 16) | 0x4001u);   /* (junk) */
    wind_test_whole_row(whole);
    blk(a);
    memset(&vv, 0, sizeof vv);
    vv.idx = 2;
    vv.r1 = 0.3f; vv.r2 = 0.6f;
    note(&vv, key);
    for (b = 0; b < 140; b++) {
        bk.bend = 2.0f * sin_turns((f32)b * 0.013f + 0.75f);          /* (down 2 first, then up 2: the LFO on pitch) */
        inst_wind.render(&vv, &bk, l, r, CTRL);
        vv.age += (f32)CTRL / 44100.0f;
        for (j = 0; j < CTRL; j++) {
            uint32_t bits;
            memcpy(&bits, &l[j], 4);
            h = (h ^ bits) * 16777619u;
        }
    }
    wind_test_whole_row(0);
    return h;
}

static void reach(void)
{
    int a, key, bad = 0;
    for (a = 0; a < NALGO; a++)
        for (key = 29; key <= 103; key++)
            if (over_junk(a, key, 0) != over_junk(a, key, 1)) {
                if (bad < 8) printf("  %s key %d reads past what it cleared\n", h1_algo_name(WIND, a), key);
                bad++;
            }
    printf("wind: %d algorithms x 75 keys over junk, %d read past their clear\n", NALGO, bad);
    CHECK(bad == 0, "a fresh note reads only what it cleared, on every key, folded both ways, the pitch bent");
}

/* a voice taken over while it sounds: a high note over junk, then a low one on the same voice, DELAY blocks on. Until
 * the high note has written its whole row, the low one starts clean; after, it keeps the bore (all of it written) */
static uint32_t taken_over_junk(int a, int delay, int whole)
{
    uint32_t i, h;
    for (i = 0; i < WIRE_ROW; i++) wire_rows[2][i] = (int16_t)(((i * 2654435761u) >> 16) | 0x4001u);
    wind_test_whole_row(whole);
    blk(a);
    memset(&vv, 0, sizeof vv);
    vv.idx = 2;
    vv.r1 = 0.3f; vv.r2 = 0.6f;
    note(&vv, 84);
    play(&vv, delay, 0);
    note(&vv, 36);
    h = play(&vv, 120, 0);
    wind_test_whole_row(0);
    return h;
}

static void reach_taken_over(void)
{
    static const int DELAY[] = {1, 2, 4, 8, 16, 32, 48, 62, 63, 64, 65, 80, 120};
    int a, d, bad = 0;
    for (a = 0; a < NALGO; a++)
        for (d = 0; d < (int)(sizeof DELAY / sizeof DELAY[0]); d++)
            if (taken_over_junk(a, DELAY[d], 0) != taken_over_junk(a, DELAY[d], 1)) {
                if (bad < 8) printf("  %s taken over %d blocks in reads past what it cleared\n", h1_algo_name(WIND, a), DELAY[d]);
                bad++;
            }
    printf("wind: %d algorithms x %d takeovers over junk, %d read past their clear\n", NALGO,
           (int)(sizeof DELAY / sizeof DELAY[0]), bad);
    CHECK(bad == 0, "a voice taken over reads only what its notes wrote or cleared");
}

/* ---- the knobs ---- */
static WindHeard with(int a, int knob, float val)
{
    float k[4];
    home(a, k);
    k[knob] = val;
    return wind_hear(a, 60, wind_test_sounding(a, 60), k, 100);
}

static void knobs(void)
{
    int a;
    for (a = 0; a < NALGO; a++) {
        char what[112];
        WindHeard dark = with(a, 3, 0.1f), bright = with(a, 3, 0.9f), b0 = with(a, 0, 0.0f), b1 = with(a, 0, 1.0f);
        snprintf(what, sizeof what, "%s: TONE 90 brighter than TONE 10 (highs %.4f against %.4f)", h1_algo_name(WIND, a),
                 bright.edge, dark.edge);
        CHECK(bright.edge > dark.edge * 1.5, what);
        snprintf(what, sizeof what, "%s: BREATH 100 breathier than BREATH 0 (noise %.3f against %.3f)", h1_algo_name(WIND, a),
                 b1.noise, b0.noise);
        CHECK(b1.noise > b0.noise, what);
    }
    for (a = 0; a < NALGO; a++) {                    /* VIBRATO: the first 200 ms as with VIBRATO 0 */
        char what[64];
        uint32_t h0, h1;
        blk(a); bk.k[2] = 0.0f; inst_wind.block(&bk);
        memset(&vv, 0, sizeof vv); note(&vv, 60); h0 = play(&vv, 270, 0);
        blk(a); bk.k[2] = 1.0f; inst_wind.block(&bk);
        memset(&vv, 0, sizeof vv); note(&vv, 60); h1 = play(&vv, 270, 0);
        snprintf(what, sizeof what, "%s: no vibrato in the first 200 ms", h1_algo_name(WIND, a));
        CHECK(h0 == h1, what);
        blk(a); bk.k[2] = 0.0f; inst_wind.block(&bk);       /* and by 0.75 s it is there */
        memset(&vv, 0, sizeof vv); note(&vv, 60); play(&vv, 1034, 0); h0 = play(&vv, 400, 0);
        blk(a); bk.k[2] = 1.0f; inst_wind.block(&bk);
        memset(&vv, 0, sizeof vv); note(&vv, 60); play(&vv, 1034, 0); h1 = play(&vv, 400, 0);
        snprintf(what, sizeof what, "%s: the vibrato there after 0.75 s", h1_algo_name(WIND, a));
        CHECK(h0 != h1, what);
    }
}

int main(void)
{
    h1_init(44100);
    in_tune();
    bottoms();
    extremes();
    models();
    reach();
    reach_taken_over();
    knobs();
    printf("wind: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
