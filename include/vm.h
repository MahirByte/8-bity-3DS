#ifndef VM_H
#define VM_H

#include <stdint.h>

#include "config.h"
#include "framebuffer.h"

typedef struct {
    uint8_t ram[RAM_SIZE];
    uint8_t reg[8];
    uint16_t pc;
    uint8_t flags;
    uint8_t halted;
    uint8_t audio_value;
} Vm;

void vm_reset(Vm *vm);
void vm_load_rom(Vm *vm, const uint8_t *rom, size_t size);
void vm_step(Vm *vm);
void vm_render_text(Vm *vm, Framebuffer *fb);

#endif
