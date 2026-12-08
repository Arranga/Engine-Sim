#ifndef SYNTH_H
#define SYNTH_H

#include <stdint.h>
#include "engine_state.h"

void synth_init(void);

/* Fill `frames` stereo frames (2 x int16 per frame) from a state snapshot. */
void synth_render(int16_t *out, uint32_t frames, const engine_state_t *s);

#endif /* SYNTH_H */
