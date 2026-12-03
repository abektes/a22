/* WIND's tuning tables: plays each algorithm of core/inst_wind.c at the table's points (sounding MIDI 24, 27 .. 108) at
 * its home knobs, velocity 100, and prints the table that puts each point on its note, for core/inst_wind.c's wind_cal.
 * It starts from the table in the core and refines it in four passes (a point moves its neighbours a little, through
 * the interpolation). A point outside an algorithm's range is skipped (its notes play an octave in); one a model cannot
 * play (silent, or no clear period) keeps its value and is named.
 *
 *   cc -std=c11 -O2 -ffp-contract=off -w core/*.c tools/wind_tune.c -o build/wind_tune -lm && build/wind_tune
 *
 * Then paste the table into core/inst_wind.c. If the saxes' bands are refitted too, tune first: tools/wind_sax.c
 * last, against the final tuning (the saxes' narrow bands move with a fraction of a cent). Then tests/wind.c. */
#include <stdio.h>
#include "../core/internal.h"
#include "../core/h1.h"
#include "wind_pitch.h"

#define WIND 14
#define NCAL 29
extern const int16_t wind_cal[NALGO][NCAL];
void wind_test_cal(const int16_t *t);            /* (core/inst_wind.c: the host plays this table instead of its own) */
int wind_test_octave(int algo);                  /* (and an algorithm's octave from the key) */
f32 wind_test_sounding(int algo, int key);       /* (the pitch a key sounds, folded into the model's range) */

static void fill_edges(int16_t *c, int a)        /* points outside the range: their nearest neighbour's (the */
{                                                /* interpolation from the range's last point to the next reads it) */
    int i, first = -1, last = -1;
    for (i = 0; i < NCAL; i++)
        if (wind_test_sounding(a, 24 + 3 * i - 12 * wind_test_octave(a)) == (f32)(24 + 3 * i)) {
            if (first < 0) first = i;
            last = i;
        }
    for (i = 0; i < first; i++) c[i] = c[first];
    for (i = last + 1; i < NCAL && last >= 0; i++) c[i] = c[last];
}

int main(void)
{
    static int16_t cal[NALGO][NCAL];
    int a, i, pass;
    h1_init(44100);
    memcpy(cal, wind_cal, sizeof cal);
    wind_test_cal(&cal[0][0]);
    for (pass = 0; pass < 4; pass++)
        for (a = 0; a < NALGO; a++) {
            uint8_t home[4];
            float k[4];
            int oct;
            knobs_home(WIND, a, home);
            for (i = 0; i < 4; i++) k[i] = (float)home[i] * 0.01f;
            oct = wind_test_octave(a);
            for (i = 0; i < NCAL; i++) {
                int sounding = 24 + 3 * i;
                WindHeard h;
                if (wind_test_sounding(a, sounding - 12 * oct) != (f32)sounding)
                    continue;                    /* (outside the range: never played, a note there is folded in) */
                h = wind_hear(a, sounding - 12 * oct, sounding, k, 100);
                if (h.reg == WP_SILENT || h.reg == WP_NONE) {
                    if (pass == 3) fprintf(stderr, "  %s at MIDI %d: %s\n", h1_algo_name(WIND, a), sounding, WP_NAME[h.reg]);
                    continue;
                }
                cal[a][i] = (int16_t)(cal[a][i] + (int)lrint(h.cents * 10.0));
            }
            fill_edges(cal[a], a);
        }
    printf("const int16_t wind_cal[NALGO][WCAL_N] = {\n");
    for (a = 0; a < NALGO; a++) {
        printf("    /* %-7s */ {", h1_algo_name(WIND, a));
        for (i = 0; i < NCAL; i++) printf("%s%d", i ? ", " : "", cal[a][i]);
        printf("},\n");
    }
    printf("};\n");
    return 0;
}
