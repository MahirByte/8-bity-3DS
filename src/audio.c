#include "audio.h"

void audio_generate_square(int16_t *samples, size_t count, uint16_t hz, uint32_t sample_rate) {
    static uint32_t phase = 0;
    uint32_t period = sample_rate / (hz ? hz : 1);
    for (size_t i = 0; i < count; ++i) {
        int16_t sample = (phase < period / 2) ? 12000 : -12000;
        samples[i] = sample;
        phase = (phase + 1) % period;
    }
}
