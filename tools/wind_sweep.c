/* WIND's sweep past tests/wind.c's grid: one algorithm on every key from F2 to G6, with BREATH and REED each at 0, at
 * home and at 100, at velocities 1, 64 and 127, and ENV VEL (the velocity's reach) at 0, home (60) and 100: 81
 * settings a key. It counts the settings that leave the note's own register or its tuning (5 cents), the way the test
 * reads them (tools/wind_pitch.h), and names the worst. Run one per algorithm, side by side:
 *
 *   cc -std=c11 -O2 -ffp-contract=off -w core/*.c tools/wind_sweep.c -o build/wind_sweep -lm
 *   for a in 0 1 2 3 4 5 6 7; do build/wind_sweep $a & done; wait
 *
 * With a second argument, the knobs are random instead (that many draws, the keys drawn too): the off-grid count. */
#include <stdio.h>
#include <stdlib.h>
#include "../core/internal.h"
#include "../core/h1.h"
#include "wind_pitch.h"

#define WIND 14

int main(int argc, char **argv)
{
    int a = argc > 1 ? atoi(argv[1]) : 0, draws = argc > 2 ? atoi(argv[2]) : 0, lo, hi, key, bad = 0, n = 0;
    uint8_t h[4];
    float home[4];
    int i;
    h1_init(44100);
    knobs_home(WIND, a, h);
    for (i = 0; i < 4; i++) home[i] = (float)h[i] * 0.01f;
    wind_test_range(a, &lo, &hi);
    if (draws) {
        uint32_t s = 12345u + (uint32_t)a;
        for (i = 0; i < draws; i++) {
            float k[4];
            int j, vel;
            WindHeard r;
            for (j = 0; j < 4; j++) { s = s * 1664525u + 1013904223u; k[j] = (float)(s >> 8) / 16777216.0f; }
            s = s * 1664525u + 1013904223u; key = 41 + (int)((s >> 8) % 51u);
            s = s * 1664525u + 1013904223u; vel = 1 + (int)((s >> 8) % 127u);
            s = s * 1664525u + 1013904223u; wp_vel_sens = (float)(s >> 8) / 16777216.0f;
            r = wind_hear(a, key, wind_test_sounding(a, key), k, vel);
            n++;
            if (r.reg != WP_OWN || fabs(r.cents) > 5.0) bad++;
        }
        printf("%-8s %d of %d random settings out\n", h1_algo_name(WIND, a), bad, n);
        return 0;
    }
    for (key = 41; key <= 91; key++) {
        int br, rd, v, vs, kbad = 0;
        for (br = 0; br < 3; br++) for (rd = 0; rd < 3; rd++) for (v = 0; v < 3; v++) for (vs = 0; vs < 3; vs++) {
            float k[4];
            int vel = v == 0 ? 1 : v == 1 ? 64 : 127;
            WindHeard r;
            memcpy(k, home, sizeof k);
            k[0] = br == 1 ? home[0] : (float)(br >> 1);
            k[1] = rd == 1 ? home[1] : (float)(rd >> 1);
            wp_vel_sens = vs == 0 ? 0.0f : vs == 1 ? 0.6f : 1.0f;
            r = wind_hear(a, key, wind_test_sounding(a, key), k, vel);
            n++;
            if (r.reg != WP_OWN || fabs(r.cents) > 5.0) {
                if (kbad < 3) printf("  %s key %d BREATH %d REED %d vel %d ENV VEL %d: %s %+.1f\n", h1_algo_name(WIND, a),
                                     key, (int)(k[0] * 100.0f + 0.5f), (int)(k[1] * 100.0f + 0.5f), vel,
                                     (int)(wp_vel_sens * 100.0f + 0.5f), r.reg == WP_OWN ? "cents" : WP_NAME[r.reg], r.cents);
                kbad++;
                bad++;
            }
        }
    }
    printf("%-8s %d of %d settings out\n", h1_algo_name(WIND, a), bad, n);
    return 0;
}
