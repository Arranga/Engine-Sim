#include "app.h"
#include "main.h"

/*
 * B1 (PA0) interrupt. CubeMX configured PA0 as a rising-edge EXTI pin, but did not
 * enable the NVIC line, so button_irq_enable() does that (called from the physics
 * task once the RTOS is running and g_evtQueue exists). The handler
 * EXTI0_IRQHandler lives in stm32f4xx_it.c and calls HAL_GPIO_EXTI_IRQHandler(),
 * which calls the function below. So this runs in interrupt context: build the event,
 * hand it to the physics task through the queue, return. Timeout MUST be 0 in an ISR.
 *
 * TODO (interview): why is it safe to call osMessageQueuePut here?
 * TODO (interview): what happens to a press if the queue is full?
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0) {
        app_evt_t e = { EVT_BUTTON, osKernelGetTickCount() };
        (void)osMessageQueuePut(g_evtQueue, &e, 0U, 0U);
    }
}

void button_irq_enable(void)
{
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0);       /* forget any press from before we were ready */
    HAL_NVIC_ClearPendingIRQ(EXTI0_IRQn);
    HAL_NVIC_SetPriority(EXTI0_IRQn, 5U, 0U);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}
