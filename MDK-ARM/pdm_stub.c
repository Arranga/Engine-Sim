/* pdm_stub.c
 *
 * ST's audio BSP supports a microphone (PDM) input, and its source references three
 * functions from ST's closed-source PDM filter library. This project only plays audio
 * and never calls BSP_AUDIO_IN_*, so these functions are never executed. The stubs exist
 * only so the linker finds the names.
 *
 * If you ever add microphone input, delete this file and link ST's real library instead
 * (Middlewares/ST/STM32_Audio/Addons/PDM/Lib).
 */
#include <stdint.h>

uint32_t PDM_Filter_Init(void *filter)
{
    (void)filter;
    return 0U;
}

uint32_t PDM_Filter_setConfig(void *filter)
{
    (void)filter;
    return 0U;
}

int32_t PDM_Filter(void *in, void *out, uint16_t gain, void *filter)
{
    (void)in; (void)out; (void)gain; (void)filter;
    return 0;
}