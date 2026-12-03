/* The saxes' bands (core/inst_wind.c, SAX_BAND): a sax plays the note itself only in a narrow band of pressure just
 * over the pressure where it starts to sound, and the band moves from semitone to semitone. For each sax algorithm and
 * each semitone of its range, this plays the note at pressures 1.00 to 1.30 times its onset, under eight conditions
 * (its home knobs; BREATH, REED and VIBRATO at their ends; velocity 1 and 127, which set how fast the breath comes in),
 * and keeps the longest run of pressures where all eight play the note itself within 5 cents. It prints the table, the
 * middle third of each run, tried at five points within it as well (else the run's centre alone); a semitone with no
 * run of three is named (its range should end before it).
 *
 *   cc -std=c11 -O2 -ffp-contract=off -w core/*.c tools/wind_sax.c -o build/wind_sax -lm && build/wind_sax
 *
 * Run it after tools/wind_tune.c, never before: the bands are narrow enough that a fraction of a cent of retuning
 * moves them. Then paste the table into core/inst_wind.c and run tests/wind.c. */
#include <stdio.h>
#include "../core/internal.h"
#include "../core/h1.h"
#include "wind_pitch.h"

#define WIND 14
#define SAX_N 46
#define NM 31                                    /* 1.00 .. 1.30 */
int wind_test_octave(int algo);
f32 wind_test_sounding(int algo, int key);
void wind_test_sax_m(f32 m);
void wind_test_range(int algo, int *lo, int *hi);

int main(void)
{
    static const char *const NAME[3] = {"ALTO", "TENOR", "SOPRANO"};
    int a;
    h1_init(44100);
    printf("static const uint8_t SAX_BAND[3][SAX_N][2] = {\n");
    for (a = 0; a < 3; a++) {
        uint8_t home[4];
        float k[8][4];
        int vel[8], c, lo, hi, s, i, oct = wind_test_octave(a);
        uint8_t band[SAX_N][2];
        knobs_home(WIND, a, home);
        for (c = 0; c < 8; c++) {
            for (i = 0; i < 4; i++) k[c][i] = (float)home[i] * 0.01f;
            vel[c] = 64;
        }
        k[1][0] = 0.0f; k[2][0] = 1.0f; k[3][1] = 0.0f; k[4][1] = 1.0f; k[5][2] = 1.0f;
        vel[6] = 1; vel[7] = 127;
        wind_test_range(a, &lo, &hi);
        for (s = 0; s < SAX_N; s++) { band[s][0] = 10; band[s][1] = 30; }
        for (s = lo; s <= hi && s - lo < SAX_N; s++) {
            int ok[NM], m, best = 0, at = 0, run = 0;
            for (m = 0; m < NM; m++) {
                ok[m] = 1;                       /* (every condition plays the note itself at this pressure) */
                wind_test_sax_m(1.0f + 0.01f * (float)m);
                for (c = 0; c < 8 && ok[m]; c++) {
                    WindHeard h = wind_hear(a, s - 12 * oct, s, k[c], vel[c]);
                    ok[m] = h.reg == WP_OWN && fabs(h.cents) <= 5.0;
                }
            }
            for (m = 0; m < NM; m++) {
                run = ok[m] ? run + 1 : 0;
                if (run > best) { best = run; at = m - run + 1; }
            }
            if (best < 3)
                fprintf(stderr, "  %s at MIDI %d: no run of three (longest %d)\n", NAME[a], s, best);
            if (best >= 1) {                     /* (the run's middle third: the pressures between the steps */
                int m0 = at + best / 3, m1 = at + best - 1 - best / 3;   /* tried are safest far from its ends) */
                int q, held = 1;
                for (q = 0; q <= 4 && held; q++) {           /* and five points within it, between the steps, held */
                    wind_test_sax_m(1.0f + 0.01f * ((float)m0 + (float)(m1 - m0) * (float)q * 0.25f));
                    for (c = 0; c < 8 && held; c++) {
                        WindHeard h = wind_hear(a, s - 12 * oct, s, k[c], vel[c]);
                        held = h.reg == WP_OWN && fabs(h.cents) <= 5.0;
                    }
                }
                if (!held) {                                 /* (else the run's centre alone) */
                    m0 = m1 = at + (best - 1) / 2;
                    fprintf(stderr, "  %s at MIDI %d: between the steps it slips; its centre alone\n", NAME[a], s);
                }
                band[s - lo][0] = (uint8_t)(m0 * 5);
                band[s - lo][1] = (uint8_t)(m1 * 5);
            }
        }
        wind_test_sax_m(0.0f);
        for (s = hi - lo + 1; s < SAX_N; s++) { band[s][0] = band[hi - lo][0]; band[s][1] = band[hi - lo][1]; }
        printf("    {   /* %s, MIDI %d up */\n       ", NAME[a], lo);
        for (s = 0; s < SAX_N; s++) printf(" {%d, %d},%s", band[s][0], band[s][1], s % 8 == 7 && s < SAX_N - 1 ? "\n       " : "");
        printf("\n    },\n");
    }
    printf("};\n");
    return 0;
}
