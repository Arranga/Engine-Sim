#ifndef AUDIO_OUT_H
#define AUDIO_OUT_H

#include <stdint.h>

/*
 * Starts the CS43L22 codec and circular DMA over `buf` (interleaved 16-bit
 * stereo, `frames` frames long). The DMA half-complete and complete interrupts
 * set FLAG_DMA_HALF / FLAG_DMA_FULL on the audio task (see audio_out.c).
 * Returns 0 on success. Only built when ENABLE_AUDIO is 1 (app.h).
 */
int audio_out_start(int16_t *buf, uint32_t frames);

#endif /* AUDIO_OUT_H */
