#include "app.h"

#if ENABLE_AUDIO

#include "audio_out.h"
#include "stm32f4_discovery_audio.h"    /* ST BSP: Drivers/BSP/STM32F4-Discovery (+ Components/cs43l22) */

/*
 * This wraps ST's Discovery BSP, which sets up I2C1 (codec control), I2S3 (data),
 * the I2S PLL and the DMA stream. Add these from STM32CubeF4 to your project:
 *   Drivers/BSP/STM32F4-Discovery/stm32f4_discovery_audio.c
 *   Drivers/BSP/STM32F4-Discovery/stm32f4_discovery.c
 *   Drivers/BSP/Components/cs43l22/cs43l22.c
 * (see FIRST_RUN.md, "Turning audio on")
 *
 * VERIFY against YOUR BSP version before trusting it:
 *   - the units of the `Size` argument of BSP_AUDIO_OUT_Play (bytes vs 16-bit words)
 *   - that the DMA stream is circular, and that its IRQ handler is wired up
 *     (add it to stm32f4xx_it.c if the BSP header says to)
 *   - the callback names below
 */

static volatile uint32_t s_dmaErrors;

int audio_out_start(int16_t *buf, uint32_t frames)
{
    if (BSP_AUDIO_OUT_Init(OUTPUT_DEVICE_HEADPHONE, 70U, AUDIO_SAMPLE_RATE) != 0) {
        return -1;
    }
    /* frames x 2 channels x 2 bytes. TODO: confirm units (see above). */
    if (BSP_AUDIO_OUT_Play((uint16_t *)buf, frames * 2U * (uint32_t)sizeof(int16_t)) != 0) {
        return -1;
    }
    return 0;
}

/* ---- DMA interrupt callbacks: they run in interrupt context ----
 * Each one only sets a thread flag and returns. All the synthesis work is
 * deferred to the audio task.
 *
 * Half-complete  => DMA is now playing the SECOND half, so the FIRST half is free to refill.
 * Complete       => DMA wrapped to the FIRST half,      so the SECOND half is free to refill.
 */
void BSP_AUDIO_OUT_HalfTransfer_CallBack(void)
{
    (void)osThreadFlagsSet(g_audioTid, FLAG_DMA_HALF);
}

void BSP_AUDIO_OUT_TransferComplete_CallBack(void)
{
    (void)osThreadFlagsSet(g_audioTid, FLAG_DMA_FULL);
}

void BSP_AUDIO_OUT_Error_CallBack(void)
{
    s_dmaErrors++;      /* TODO: surface this (LED? counter you can watch in the debugger) */
}

#endif /* ENABLE_AUDIO */
