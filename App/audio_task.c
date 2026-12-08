#include "app.h"

#if ENABLE_AUDIO

#include "engine_state.h"
#include "synth.h"
#include "audio_out.h"
#include <string.h>

/*
 * DMA plays this buffer in a circle. It is split in two halves: while DMA plays
 * one half, this task fills the other. Layout: interleaved L,R int16.
 */
#define HALF_SAMPLES    (AUDIO_FRAMES_PER_HALF * 2U)            /* int16 per half  */
static int16_t s_dmaBuf[HALF_SAMPLES * 2U];

static volatile uint32_t s_underruns;   /* both flags set at once = we missed a deadline */

void audio_task(void *arg)
{
    (void)arg;

    synth_init();
    memset(s_dmaBuf, 0, sizeof(s_dmaBuf));

    if (audio_out_start(s_dmaBuf, AUDIO_FRAMES_PER_HALF * 2U) != 0) {
        app_fatal(FATAL_AUDIO);
    }

    for (;;) {
        /* Sleep until the DMA ISR says a half is free. The 100 ms timeout means
         * "DMA has stalled" instead of silently hanging forever. */
        uint32_t f = osThreadFlagsWait(FLAG_DMA_HALF | FLAG_DMA_FULL, osFlagsWaitAny, 100U);
        if ((f & osFlagsError) != 0U) {
            continue;   /* TODO: DMA stalled -- restart it? at least record it */
        }

        if (f == (FLAG_DMA_HALF | FLAG_DMA_FULL)) {
            s_underruns++;
        }

        /* Hold the mutex only long enough to COPY the state, then synthesize
         * with the lock released. Why does that matter? (interview) */
        engine_state_t snap;
        engine_state_get(&snap);

        if ((f & FLAG_DMA_HALF) != 0U) {
            synth_render(&s_dmaBuf[0], AUDIO_FRAMES_PER_HALF, &snap);
        }
        if ((f & FLAG_DMA_FULL) != 0U) {
            synth_render(&s_dmaBuf[HALF_SAMPLES], AUDIO_FRAMES_PER_HALF, &snap);
        }
        /* TODO: measure how long synth_render takes (DWT->CYCCNT) and compare it
         * to the 5.33 ms budget. */
    }
}

#endif /* ENABLE_AUDIO */
