#ifndef BOOT_UI_H
#define BOOT_UI_H

#include <stddef.h>
#include <stdint.h>

#include "framebuffer.h"
#include "vm.h"

typedef struct {
    const char *name;
    const char *b64;
} GameEntry;

typedef enum {
    BOOT_BIOS,
    BOOT_SELECTOR,
    BOOT_RUNNING,
} BootState;

typedef struct {
    BootState state;
    uint32_t ticks;
    uint32_t selection;
} BootUi;

void boot_init(BootUi *ui);
void boot_tick(Vm *vm, BootUi *ui, Framebuffer *fb);

#endif
