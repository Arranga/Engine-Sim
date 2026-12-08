#include "app.h"
#include "engine_state.h"

/*
 * Physics task = an event loop. It blocks on ONE queue and reacts to:
 *   EVT_TICK       every 10 ms: advance the engine model
 *   EVT_BUTTON     shift request (from the B1 interrupt)
 *   EVT_SHIFT_DONE the shift-cut timer expired
 *
 * Its own variables (rpm, gear, ...) are private; it PUBLISHES them to the
 * shared engine_state_t at the end of each tick.
 */

/* Overall ratio (gearbox x final drive): engine revs per wheel rev. Rough. TODO: tune. */
static const float k_ratio[NUM_GEARS] = { 14.0f, 8.6f, 5.9f, 4.3f, 3.3f };


#define KPH_PER_RPM_PER_RATIO  0.117f   /* ~1.95 m tyre circumference: kph = rpm / ratio * this */

#define ACCEL_RPM_PER_S     6000.0f     /* full throttle in gear 1.  TODO: tune         */
#define DRAG_RPM_PER_S      2500.0f     /* engine braking at redline.  TODO: tune       */
#define BRAKE_RPM_PER_S     5000.0f     /* full brake.  TODO: tune                      */
#define LIMITER_RESUME_RPM  (ENGINE_LIMITER_RPM - 200.0f)
#define DOWNSHIFT_BRAKE     0.5f        /* press the button while tilted back this far to downshift */

void physics_task(void *arg)
{
    (void)arg;

    /* Safe to take button interrupts now: the queue exists and the kernel is running. */
    button_irq_enable();
		/* Start the 10 ms tick from a running thread; check the result instead of ignoring it. */
		if (osTimerStart(g_tickTimer, PHYSICS_TICK_MS) != osOK) {
    app_fatal(FATAL_RTOS_CREATE);       /* green LED alone */
		}

    const float dt = (float)PHYSICS_TICK_MS / 1000.0f;

    float    rpm      = ENGINE_IDLE_RPM;
    uint8_t  gear     = 1U;
    bool     shifting = false;
    bool     limiter  = false;
    uint32_t lastBtn  = 0U - BUTTON_DEBOUNCE_MS;   /* unsigned wrap: first press accepted */

    for (;;) {
        app_evt_t evt;
        if (osMessageQueueGet(g_evtQueue, &evt, NULL, osWaitForever) != osOK) {
            continue;
        }

        switch (evt.type) {

        case EVT_TICK: {
            engine_state_t in;
            engine_state_get(&in);              /* only throttle/brake/calibrated are used here */

            float throttle = in.calibrated ? in.throttle : 0.0f;
            float brake    = in.calibrated ? in.brake    : 0.0f;

            /* Throttle is cut during a shift and while the limiter is active. */
            if (shifting || limiter) {
                throttle = 0.0f;
            }

            /* Crude model. TODO: replace with a torque-curve lookup, and think about
             * what the real physics is (torque, gear ratio, vehicle inertia). */
            float ratioScale = k_ratio[gear - 1U] / k_ratio[0];
            float rpmDot = (throttle * ACCEL_RPM_PER_S * ratioScale)
                         - (DRAG_RPM_PER_S * (rpm / ENGINE_REDLINE_RPM))
                         - (brake * BRAKE_RPM_PER_S);

            rpm += rpmDot * dt;
            if (rpm < ENGINE_IDLE_RPM) {
                rpm = ENGINE_IDLE_RPM;          /* idle governor */
            }

            /* Rev limiter with hysteresis. Cutting throttle lets drag pull the revs back
             * down, then the throttle returns: that is the "bounce". */
            if (rpm >= ENGINE_LIMITER_RPM) {
                limiter = true;
            } else if (rpm < LIMITER_RESUME_RPM) {
                limiter = false;
            }

            float speed = (rpm / k_ratio[gear - 1U]) * KPH_PER_RPM_PER_RATIO;

            engine_state_set_engine(rpm, speed, gear, shifting, limiter);
            (void)osThreadFlagsSet(g_ledTid, FLAG_LED_UPDATE);
            break;
        }

        case EVT_BUTTON: {
            if ((evt.timestamp_ms - lastBtn) < BUTTON_DEBOUNCE_MS) {
                break;                          /* contact bounce */
            }
            lastBtn = evt.timestamp_ms;

            if (shifting) {
                break;                          /* one shift at a time */
            }

            engine_state_t in;
            engine_state_get(&in);
            bool wantDown = in.calibrated && (in.brake > DOWNSHIFT_BRAKE);

            uint8_t newGear = gear;
            if (wantDown && (gear > 1U)) {
                newGear = (uint8_t)(gear - 1U);
            } else if (!wantDown && (gear < NUM_GEARS)) {
                newGear = (uint8_t)(gear + 1U);
            }

            if (newGear != gear) {
                /* Engine speed follows the wheels, so it changes by the ratio change. */
                rpm *= k_ratio[newGear - 1U] / k_ratio[gear - 1U];
                if (rpm > ENGINE_LIMITER_RPM) {
                    rpm = ENGINE_LIMITER_RPM;
                }
                gear     = newGear;
                shifting = true;
                (void)osTimerStart(g_shiftTimer, SHIFT_CUT_MS);
            }
            break;
        }

        case EVT_SHIFT_DONE:
            shifting = false;
            break;

        default:
            break;
        }
    }
}
