#include "app.h"
#include "engine_state.h"
#include "main.h"       /* LED_xxx pin names from CubeMX */



static void leds_set(bool green, bool orange, bool red, bool blue)
{
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port,  LED_GREEN_Pin,  green  ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_ORANGE_GPIO_Port, LED_ORANGE_Pin, orange ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_RED_GPIO_Port,    LED_RED_Pin,    red    ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_BLUE_GPIO_Port,   LED_BLUE_Pin,   blue   ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void led_task(void *arg)
{
    (void)arg;

    for (;;) {
        /* Woken by the physics task after every update (every 10 ms). */
        (void)osThreadFlagsWait(FLAG_LED_UPDATE, osFlagsWaitAny, osWaitForever);
				

        engine_state_t s;
        engine_state_get(&s);

        /* A blink phase from the kernel tick: no extra timer needed. */
        uint32_t now       = osKernelGetTickCount();
        bool     blinkSlow = ((now / 100U) & 1U) != 0U;     /* ~5 Hz  */
        bool     blinkFast = ((now / 50U)  & 1U) != 0U;     /* ~10 Hz */

        if (!s.calibrated) {
            /* Hold the board still in your neutral position until the blue LED stops. */
            leds_set(false, false, false, blinkSlow);
            continue;
        }

#if (LED_MODE == 1)
        /* Bring-up view: check tilt direction and the button. */
        (void)blinkSlow;
        (void)blinkFast;
        leds_set(s.throttle > 0.05f, s.shifting, s.brake > 0.05f, s.limiter);
#else
        if (s.limiter) {
            leds_set(blinkFast, blinkFast, blinkFast, blinkFast);   /* limiter: flash everything */
        } else {
            float frac = (s.rpm - ENGINE_IDLE_RPM) / (ENGINE_REDLINE_RPM - ENGINE_IDLE_RPM);
            /* TODO: pick thresholds that feel right. */
            leds_set(frac > 0.40f, frac > 0.65f, frac > 0.85f, frac > 0.95f);
        }
        (void)blinkSlow;
        /* TODO: decide what the LEDs show while s.shifting is true. */
#endif
    }
}
