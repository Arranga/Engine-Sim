#ifndef ENGINE_STATE_H
#define ENGINE_STATE_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Shared engine state. Every field lives behind ONE mutex so that a reader
 * always sees a consistent snapshot (rpm, gear and limiter that belong together).
 *
 *   written by the sensor task : throttle, brake, calibrated
 *   written by the physics task: rpm, speed_kph, gear, shifting, limiter
 *   read by audio + LED tasks  : everything (via a snapshot copy)
 *
 * Never call these from an ISR: a mutex cannot be taken in interrupt context.
 */
typedef struct {
    float   throttle;     /* 0..1 */
    float   brake;        /* 0..1 */
    float   rpm;
    float   speed_kph;
    uint8_t gear;         /* 1..NUM_GEARS */
    bool    shifting;
    bool    limiter;
    bool    calibrated;   /* false until the sensor task has zeroed the tilt */
} engine_state_t;

void engine_state_init(void);

/* Copy the whole state out under the lock. Keep the lock time tiny. */
void engine_state_get(engine_state_t *out);

/* Sensor task only */
void engine_state_set_input(float throttle, float brake);
void engine_state_set_calibrated(bool calibrated);

/* Physics task only */
void engine_state_set_engine(float rpm, float speed_kph, uint8_t gear,
                             bool shifting, bool limiter);

#endif /* ENGINE_STATE_H */
