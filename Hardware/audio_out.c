#include "app.h"

#if ENABLE_AUDIO

#include "audio_out.h"
#include "main.h"
#include "stm32f4_discovery_audio.h"    /* ST BSP: Drivers/BSP/STM32F4-Discovery (+ Components/cs43l22) */

/*
 * This wraps ST's Discovery BSP, which sets up I2C1 (codec control), I2S3 (data),
 * the I2S PLL and the DMA stream. See FIRST_RUN.md, "Turning audio on", for the
 * files to add from STM32CubeF4.
 *
 * Facts about the BSP that this file depends on (from its source):
 *   - BSP_AUDIO_OUT_Play(buf, Size): Size is in BYTES.
 *   - The BSP sets the TX DMA up as DMA_NORMAL (play once and stop). We want a
 *     ring buffer that never stops, so audio_out_start() switches it to circular
 *     before starting. Without that you hear one 10 ms burst and then silence.
 *   - HAL_I2S_TxHalfCpltCallback / HAL_I2S_TxCpltCallback (defined in the BSP)
 *     call the BSP_AUDIO_OUT_*_CallBack functions below.
 *   - The DMA stream's interrupt handler is NOT in the BSP: you add it to
 *     stm32f4xx_it.c (see FIRST_RUN.md).
 */

#define AUDIO_VOLUME    60U     /* 0..100. Start low: headphones can be loud.  */

extern I2S_HandleTypeDef hAudioOutI2s;      /* global, defined in stm32f4_discovery_audio.c */

static volatile uint32_t s_dmaErrors;

int audio_out_start(int16_t *buf, uint32_t frames)
{
    if (BSP_AUDIO_OUT_Init(OUTPUT_DEVICE_HEADPHONE, AUDIO_VOLUME, AUDIO_SAMPLE_RATE) != 0) {
        return -1;
    }

    /* 1. Make the DMA circular. The HAL's I2S "transfer complete" handler looks at
     *    Init.Mode, so change the field AND re-run HAL_DMA_Init to program the hardware. */
    hAudioOutI2s.hdmatx->Init.Mode = DMA_CIRCULAR;
    if (HAL_DMA_Init(hAudioOutI2s.hdmatx) != HAL_OK) {
        return -1;
    }

    /* 2. CubeMX's HAL_I2S_MspInit also enabled the SPI3 interrupt, but its handler in
     *    stm32f4xx_it.c serves CubeMX's own (unused) handle, so it could never clear an
     *    I2S error flag and would hang the CPU. Audio uses the DMA interrupt instead. */
    HAL_NVIC_DisableIRQ(SPI3_IRQn);

    /* frames x 2 channels x 2 bytes */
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
