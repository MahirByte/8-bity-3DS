#include <stdint.h>

#include "audio.h"
#include "boot_ui.h"
#include "framebuffer.h"
#include "vm.h"

int main(void) {
    Vm vm;
    Framebuffer fb;
    BootUi ui;

    vm_reset(&vm);
    boot_init(&ui);
    framebuffer_clear(&fb, 0x000000FF);

    for (int frame = 0; frame < 600; ++frame) {
        if (ui.state == BOOT_RUNNING) {
            for (int step = 0; step < 100; ++step) {
                vm_step(&vm);
            }
        }
        boot_tick(&vm, &ui, &fb);
    }

    int16_t samples[512];
    audio_generate_square(samples, 512, 440, 44100);

    return 0;
}
