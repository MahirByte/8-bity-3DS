#ifndef AUDIO_H
#define AUDIO_H

#include <stddef.h>
#include <stdint.h>

void audio_generate_square(int16_t *samples, size_t count, uint16_t hz, uint32_t sample_rate);

#endif
