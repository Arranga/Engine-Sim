#include "synth.h"
#include "app.h"
#include <math.h>

/*
 * Starter synth: ONE sine at the engine's firing frequency, so you can hear
 * rpm -> pitch working end to end. The real engine sound is up to you.
 * (Only used when ENABLE_AUDIO is 1 in app.h.)
 *
 * Firing frequency of a 4-cylinder 4-stroke: 2 firings per revolution
 *   f_fire = rpm / 60 * 2 = rpm / 30     (800 rpm ~ 27 Hz, 7000 rpm ~ 233 Hz)
 *
 * Phase accumulator: a uint32 where 2^32 = one full cycle. Adding `inc` each
 * sample steps the phase; the top bits index a sine table. The uint32 wraps
 * on overflow, which is exactly what a phase should do.
 */
#define TABLE_BITS      10U
#define TABLE_SIZE      (1U << TABLE_BITS)
#define TWO_PI          6.28318530718f
#define AMPLITUDE       8000.0f         /* of 32767. TODO: scale with throttle/load */

static float    s_sine[TABLE_SIZE];
static uint32_t s_phase;
static float    s_rpmSmooth = ENGINE_IDLE_RPM;

void synth_init(void)
{
    for (uint32_t i = 0U; i < TABLE_SIZE; i++) {
        s_sine[i] = sinf(TWO_PI * (float)i / (float)TABLE_SIZE);
    }
    s_phase = 0U;
}

void synth_render(int16_t *out, uint32_t frames, const engine_state_t *s)
{
    /* Smooth rpm so the pitch glides instead of stepping every 10 ms.
     * TODO: interpolate per SAMPLE instead of per buffer. */
    s_rpmSmooth += 0.3f * (s->rpm - s_rpmSmooth);

    float    fFire = s_rpmSmooth / 30.0f;
    uint32_t inc   = (uint32_t)((fFire / (float)AUDIO_SAMPLE_RATE) * 4294967296.0f);

    for (uint32_t i = 0U; i < frames; i++) {
        uint32_t idx = s_phase >> (32U - TABLE_BITS);
        float v = s_sine[idx];

        /* TODO (the actual engine sound):
         *  - add harmonics: harmonic k reads s_sine[(s_phase * k) >> (32 - TABLE_BITS)]
         *    (multiplying the uint32 phase by k wraps correctly for free)
         *  - weight the harmonics by throttle/load (more bite under load)
         *  - mix in low-passed noise for intake/exhaust texture
         *  - cut or flutter the output while s->limiter is set
         *  - mind the headroom: the sum of weights must stay under 1.0 */

        int16_t sample = (int16_t)(v * AMPLITUDE);
        out[2U * i]      = sample;      /* left  */
        out[2U * i + 1U] = sample;      /* right */
        s_phase += inc;
    }
}
