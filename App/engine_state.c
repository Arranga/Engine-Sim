#include "engine_state.h"
#include "app.h"
#include "cmsis_os2.h"

static engine_state_t s_state;
static osMutexId_t    s_mutex;

void engine_state_init(void)
{
    /* Priority inheritance: the audio task (highest priority) may have to wait
     * for a lower-priority task that holds this mutex. Without inheritance a
     * medium-priority task could starve the holder and stall the audio. */
    const osMutexAttr_t attr = {
        .name      = "engine_state",
        .attr_bits = osMutexPrioInherit,
    };
    s_mutex = osMutexNew(&attr);
    if (s_mutex == NULL) {
        app_fatal(FATAL_MUTEX);
    }

    s_state = (engine_state_t){ .rpm = ENGINE_IDLE_RPM, .gear = 1U };
}

void engine_state_get(engine_state_t *out)
{
    (void)osMutexAcquire(s_mutex, osWaitForever);
    *out = s_state;
    (void)osMutexRelease(s_mutex);
}

void engine_state_set_input(float throttle, float brake)
{
    (void)osMutexAcquire(s_mutex, osWaitForever);
    s_state.throttle = throttle;
    s_state.brake    = brake;
    (void)osMutexRelease(s_mutex);
}

void engine_state_set_calibrated(bool calibrated)
{
    (void)osMutexAcquire(s_mutex, osWaitForever);
    s_state.calibrated = calibrated;
    (void)osMutexRelease(s_mutex);
}

void engine_state_set_engine(float rpm, float speed_kph, uint8_t gear,
                             bool shifting, bool limiter)
{
    (void)osMutexAcquire(s_mutex, osWaitForever);
    s_state.rpm       = rpm;
    s_state.speed_kph = speed_kph;
    s_state.gear      = gear;
    s_state.shifting  = shifting;
    s_state.limiter   = limiter;
    (void)osMutexRelease(s_mutex);
}
