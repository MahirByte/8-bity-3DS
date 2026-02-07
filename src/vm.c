#include "vm.h"

#include <string.h>

#define FLAG_Z 0x01
#define FLAG_C 0x02

static void vm_set_flag(Vm *vm, uint8_t flag, int value) {
    if (value) {
        vm->flags |= flag;
    } else {
        vm->flags &= (uint8_t)~flag;
    }
}

static uint8_t vm_fetch8(Vm *vm) {
    return vm->ram[vm->pc++];
}

static uint16_t vm_fetch16(Vm *vm) {
    uint8_t lo = vm_fetch8(vm);
    uint8_t hi = vm_fetch8(vm);
    return (uint16_t)(lo | (hi << 8));
}

static void vm_write_mem(Vm *vm, uint16_t addr, uint8_t value) {
    vm->ram[addr] = value;
}

static uint8_t vm_read_mem(Vm *vm, uint16_t addr) {
    return vm->ram[addr];
}

void vm_reset(Vm *vm) {
    memset(vm, 0, sizeof(*vm));
}

void vm_load_rom(Vm *vm, const uint8_t *rom, size_t size) {
    size_t copy_size = size < MAX_ROM_SIZE ? size : MAX_ROM_SIZE;
    memcpy(vm->ram, rom, copy_size);
    vm->pc = 4;
    vm->halted = 0;
}

void vm_step(Vm *vm) {
    if (vm->halted) {
        return;
    }

    uint8_t opcode = vm_fetch8(vm);
    switch (opcode) {
        case 0x00: // NOP
            break;
        case 0x10: { // LDI r, imm
            uint8_t reg = vm_fetch8(vm) & 0x07;
            uint8_t imm = vm_fetch8(vm);
            vm->reg[reg] = imm;
            vm_set_flag(vm, FLAG_Z, imm == 0);
            break;
        }
        case 0x11: { // LDM r, addr
            uint8_t reg = vm_fetch8(vm) & 0x07;
            uint16_t addr = vm_fetch16(vm);
            vm->reg[reg] = vm_read_mem(vm, addr);
            vm_set_flag(vm, FLAG_Z, vm->reg[reg] == 0);
            break;
        }
        case 0x12: { // STM r, addr
            uint8_t reg = vm_fetch8(vm) & 0x07;
            uint16_t addr = vm_fetch16(vm);
            vm_write_mem(vm, addr, vm->reg[reg]);
            break;
        }
        case 0x20: { // ADD r0, r1
            uint8_t r0 = vm_fetch8(vm) & 0x07;
            uint8_t r1 = vm_fetch8(vm) & 0x07;
            uint16_t sum = (uint16_t)vm->reg[r0] + (uint16_t)vm->reg[r1];
            vm->reg[r0] = (uint8_t)sum;
            vm_set_flag(vm, FLAG_C, sum > 0xFF);
            vm_set_flag(vm, FLAG_Z, vm->reg[r0] == 0);
            break;
        }
        case 0x21: { // SUB r0, r1
            uint8_t r0 = vm_fetch8(vm) & 0x07;
            uint8_t r1 = vm_fetch8(vm) & 0x07;
            int16_t diff = (int16_t)vm->reg[r0] - (int16_t)vm->reg[r1];
            vm->reg[r0] = (uint8_t)diff;
            vm_set_flag(vm, FLAG_C, diff < 0);
            vm_set_flag(vm, FLAG_Z, vm->reg[r0] == 0);
            break;
        }
        case 0x30: { // JMP addr
            uint16_t addr = vm_fetch16(vm);
            vm->pc = addr;
            break;
        }
        case 0x31: { // JZ addr
            uint16_t addr = vm_fetch16(vm);
            if (vm->flags & FLAG_Z) {
                vm->pc = addr;
            }
            break;
        }
        case 0x32: { // JNZ addr
            uint16_t addr = vm_fetch16(vm);
            if (!(vm->flags & FLAG_Z)) {
                vm->pc = addr;
            }
            break;
        }
        case 0x40: { // OUT r -> audio port
            uint8_t reg = vm_fetch8(vm) & 0x07;
            vm->audio_value = vm->reg[reg];
            break;
        }
        case 0x41: { // IN r (reads zero for now)
            uint8_t reg = vm_fetch8(vm) & 0x07;
            vm->reg[reg] = 0;
            vm_set_flag(vm, FLAG_Z, 1);
            break;
        }
        case 0xFF: // HLT
            vm->halted = 1;
            break;
        default:
            vm->halted = 1;
            break;
    }
}

void vm_render_text(Vm *vm, Framebuffer *fb) {
    for (int row = 0; row < TEXT_ROWS; ++row) {
        for (int col = 0; col < TEXT_COLS; ++col) {
            uint16_t addr = (uint16_t)(VIDEO_BASE + row * TEXT_COLS + col);
            char c = (char)vm->ram[addr];
            draw_char(fb, col * 8, row * 8, c ? c : ' ', 0xFFFFFFFF, 0x000000FF);
        }
    }
}
