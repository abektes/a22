/* WIND's pitch on the host: one voice of core/inst_wind.c held, its period read by autocorrelation, and whether it plays
 * in the note's own register. Shared by tools/wind_tune.c (which fits the tuning tables) and tests/wind.c (which holds
 * them). Include after core/internal.h, in one file only. h1_init must have run (the sine table). */
#include <math.h>
#include <string.h>

extern const InstDef inst_wind;

enum { WP_SILENT = 0, WP_OWN, WP_OCTAVE, WP_TWELFTH, WP_NONE };
static const char *const WP_NAME[5] = {"silent", "", "8va", "12th", "no period"};

typedef struct WindHeard { double cents, rms, noise, edge; int reg; } WindHeard;   /* noise: the share not periodic; edge: the rms of
                                                                                     * the sample-to-sample change (the highs) */

#define WP_N 66150                       /* 1.5 s rendered; the read is 0.7 s on, for half a second */
#define WP_OFF 30870
#define WP_LEN 22050
static float wp_buf[WP_N];
static float wp_vel_sens = 0.6f;            /* (ENV VEL, the mod envelope's velocity: 0.6 its home) */

/* Holds KEY (a MIDI note: the engine adds the algorithm's octave) on ALGO with knobs K (0..1) at velocity VEL, and
 * reads it against SOUNDING, the pitch it should sound (MIDI). */
static WindHeard wind_hear_bent(int algo, int key, double sounding, const float k[4], int vel, float bend);
static WindHeard wind_hear(int algo, int key, double sounding, const float k[4], int vel)
{
    return wind_hear_bent(algo, key, sounding, k, vel, 0.0f);
}
/* the same with the pitch bent (GLO's TUNE, a glide, the LFO on pitch): SOUNDING is then where it should sound */
static WindHeard wind_hear_bent(int algo, int key, double sounding, const float k[4], int vel, float bend)
{
    static Voice v;
    static double rr[4096];
    Blk b;
    float l[CTRL], r[CTRL];
    int n = 0, i, j, lag, bl = 0, lo, hi;
    double best = -1e30, r0 = 0.0, ex;
    WindHeard h = {0.0, 0.0, 0.0, 0.0, WP_SILENT};
    memset(&v, 0, sizeof v);
    memset(&b, 0, sizeof b);
    for (i = 0; i < 4; i++) b.k[i] = k[i];
    b.algo = algo;
    b.sr = 44100.0f;
    b.isr = 1.0f / 44100.0f;
    b.vel_sens = wp_vel_sens;
    b.bend = bend;
    inst_wind.block(&b);
    v.stage = 3;
    v.gate = 1;
    v.pitch = v.target = (f32)key;
    v.vel = (uint8_t)vel;
    v.vel_f = (f32)vel / 127.0f;
    v.r1 = 0.25f;
    v.r2 = 0.5f;
    inst_wind.note(&v, &b);
    v.env = 1.0f;
    while (n < WP_N) {
        inst_wind.render(&v, &b, l, r, CTRL);
        v.age += (f32)CTRL / 44100.0f;
        for (j = 0; j < CTRL && n < WP_N; j++) wp_buf[n++] = l[j];
    }
    for (i = WP_OFF; i < WP_OFF + WP_LEN; i++) {
        double dd = (double)wp_buf[i] - wp_buf[i - 1];
        r0 += (double)wp_buf[i] * wp_buf[i];
        h.edge += dd * dd;
    }
    h.rms = sqrt(r0 / WP_LEN);
    h.edge = sqrt(h.edge / WP_LEN);
    if (h.rms < 0.01) return h;
    ex = 44100.0 / (440.0 * pow(2.0, (sounding - 69.0) / 12.0));
    lo = (int)(ex * 0.8);
    hi = (int)(ex * 1.25) + 2;
    if (lo < 2 || hi >= 4000 || WP_OFF + WP_LEN + hi >= WP_N) { h.reg = WP_NONE; return h; }
    for (lag = lo; lag <= hi; lag++) {
        double s = 0.0;
        for (i = WP_OFF; i < WP_OFF + WP_LEN; i++) s += (double)wp_buf[i] * wp_buf[i + lag];
        rr[lag] = s;
        if (s > best) { best = s; bl = lag; }
    }
    if (bl <= lo || bl >= hi) { h.reg = WP_NONE; return h; }
    {
        double a = rr[bl - 1], c = rr[bl + 1], m = rr[bl], den = a - 2.0 * m + c;
        double p = bl + (den != 0.0 ? 0.5 * (a - c) / den : 0.0), h2 = 0.0, h3 = 0.0;
        int l2 = (int)(p / 2.0 + 0.5), l3 = (int)(p / 3.0 + 0.5);
        h.cents = 1200.0 * log2(ex / p);
        h.noise = 1.0 - best / r0;
        for (i = WP_OFF; i < WP_OFF + WP_LEN; i++) {
            h2 += (double)wp_buf[i] * wp_buf[i + l2];
            h3 += (double)wp_buf[i] * wp_buf[i + l3];
        }
        if (best < 0.5 * r0) h.reg = WP_NONE;            /* (no strong period at all) */
        else if (h2 > 0.85 * best) h.reg = WP_OCTAVE;    /* (as strong at half the period: an octave up) */
        else if (h3 > 0.85 * best) h.reg = WP_TWELFTH;
        else h.reg = WP_OWN;
    }
    return h;
}
