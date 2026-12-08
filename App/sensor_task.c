#include "app.h"
#include "engine_state.h"
#include "lis3dsh.h"

/* Which raw axis is "forward" when you hold the board the way you will play.
 * Change .y to .x if tilting forward does nothing; flip TILT_SIGN (app.h) if it is reversed. */
#define TILT_RAW(r)         ((float)(r).y)

/* +/-2 g range: about 0.06 mg per LSB. VERIFY in the datasheet. */
#define LSB_TO_G            0.00006f
#define CAL_SAMPLES         64U         /* 64 x 10 ms = 0.64 s holding the board still */
#define LPF_ALPHA           0.2f        /* one-pole low-pass: higher = faster, noisier */
#define DEADZONE_G          0.03f       /* ignore tiny tilts so idle is steady         */
#define FULL_TILT_G         0.45f       /* axis reading that means "floor it" (~27 deg) */



static float clampf(float v, float lo, float hi)
{
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

/* Paced by the tick timer's FLAG_SAMPLE, so it never busy-waits.
 * Averages the "forward" axis while the board is held in its neutral position. */
static void calibrate(float *offset)
{
    float sum = 0.0f;
    uint32_t n = 0U;

    while (n < CAL_SAMPLES) {
        uint32_t f = osThreadFlagsWait(FLAG_SAMPLE, osFlagsWaitAny, 50U);
        lis3dsh_raw_t raw;
        if (((f & osFlagsError) == 0U) && (lis3dsh_read_raw(&raw) == 0)) {
            sum += TILT_RAW(raw) * LSB_TO_G;
            n++;
        }
    }
    *offset = sum / (float)CAL_SAMPLES;
}

void sensor_task(void *arg)
{
    (void)arg;

    if (lis3dsh_init() != 0) {
        app_fatal(FATAL_ACCEL);
    }

    float offset = 0.0f;
    calibrate(&offset);
    engine_state_set_calibrated(true);      /* the LED task stops blinking "calibrating" */

    float filt = 0.0f;

    for (;;) {
        /* Wake on the timer's flag. The 50 ms timeout is a watchdog: if the
         * timer ever stops we notice instead of blocking forever. */
        uint32_t f = osThreadFlagsWait(FLAG_SAMPLE, osFlagsWaitAny, 50U);
        if ((f & osFlagsError) != 0U) {
            continue;   /* TODO: count timeouts, show a fault */
        }

        lis3dsh_raw_t raw;
        if (lis3dsh_read_raw(&raw) != 0) {
            continue;   /* TODO: count SPI errors */
        }

        float tilt = TILT_SIGN * ((TILT_RAW(raw) * LSB_TO_G) - offset);
        filt += LPF_ALPHA * (tilt - filt);

        /* Tilt forward = throttle, tilt back = brake. */
        float throttle = 0.0f;
        float brake    = 0.0f;
        if (filt > DEADZONE_G) {
            throttle = clampf((filt - DEADZONE_G) / (FULL_TILT_G - DEADZONE_G), 0.0f, 1.0f);
        } else if (filt < -DEADZONE_G) {
            brake = clampf((-filt - DEADZONE_G) / (FULL_TILT_G - DEADZONE_G), 0.0f, 1.0f);
        }

        engine_state_set_input(throttle, brake);
    }
}
