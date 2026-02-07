#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../third_party/font8x8_basic.h"

#define SCREEN_SIZE 999
#define FRAMEBUFFER_SIZE (SCREEN_SIZE * SCREEN_SIZE)
#define TEXT_COLS (SCREEN_SIZE / 8)
#define TEXT_ROWS (SCREEN_SIZE / 8)

#define RAM_SIZE 65536
#define MAX_ROM_SIZE 32768
#define VIDEO_BASE 0x9000
#define AUDIO_PORT 0x10

#define FLAG_Z 0x01
#define FLAG_C 0x02

typedef struct {
    uint8_t ram[RAM_SIZE];
    uint8_t reg[8];
    uint16_t pc;
    uint8_t flags;
    uint8_t halted;
    uint8_t audio_value;
} Vm;

typedef struct {
    uint32_t pixels[FRAMEBUFFER_SIZE];
} Framebuffer;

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

static const char *kGameSelectorTitle = "GAME SELECTOR";
static const char *kBiosTitle = "8-BITY BIOS";
static const char *kHintLine = "AUTO-BOOT IN 3 SECONDS";

static const GameEntry kGames[] = {
    {
        .name = "DEMO PONG",
        .b64 = "OEIzRBAAUhIAAJAQAEUSAAGQEABBEgACkBAARBIAA5AQAFkSAASQ/w==",
    },
};

static void framebuffer_clear(Framebuffer *fb, uint32_t color) {
    for (size_t i = 0; i < FRAMEBUFFER_SIZE; ++i) {
        fb->pixels[i] = color;
    }
}

static void framebuffer_put_pixel(Framebuffer *fb, int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= SCREEN_SIZE || y >= SCREEN_SIZE) {
        return;
    }
    fb->pixels[y * SCREEN_SIZE + x] = color;
}

static void draw_char(Framebuffer *fb, int x, int y, char c, uint32_t fg, uint32_t bg) {
    const uint8_t *glyph = font8x8_basic[(uint8_t)c];
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            uint8_t mask = 1u << col;
            uint32_t color = (glyph[row] & mask) ? fg : bg;
            framebuffer_put_pixel(fb, x + col, y + row, color);
        }
    }
}

static void draw_string(Framebuffer *fb, int x, int y, const char *text, uint32_t fg, uint32_t bg) {
    int cx = x;
    int cy = y;
    for (const char *p = text; *p; ++p) {
        if (*p == '\n') {
            cx = x;
            cy += 8;
            continue;
        }
        draw_char(fb, cx, cy, *p, fg, bg);
        cx += 8;
    }
}

static void vm_reset(Vm *vm) {
    memset(vm, 0, sizeof(*vm));
}

static void vm_load_rom(Vm *vm, const uint8_t *rom, size_t size) {
    size_t copy_size = size < MAX_ROM_SIZE ? size : MAX_ROM_SIZE;
    memcpy(vm->ram, rom, copy_size);
    vm->pc = 4;
    vm->halted = 0;
}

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

static void vm_step(Vm *vm) {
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

static void vm_render_text(Vm *vm, Framebuffer *fb) {
    for (int row = 0; row < TEXT_ROWS; ++row) {
        for (int col = 0; col < TEXT_COLS; ++col) {
            uint16_t addr = (uint16_t)(VIDEO_BASE + row * TEXT_COLS + col);
            char c = (char)vm->ram[addr];
            draw_char(fb, col * 8, row * 8, c ? c : ' ', 0xFFFFFFFF, 0x000000FF);
        }
    }
}

static int base64_value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static size_t base64_decode(const char *input, uint8_t *output, size_t max_out) {
    size_t out_len = 0;
    int val = 0;
    int bits = -8;
    for (const char *p = input; *p; ++p) {
        if (*p == '=') break;
        int v = base64_value(*p);
        if (v < 0) continue;
        val = (val << 6) + v;
        bits += 6;
        if (bits >= 0) {
            if (out_len < max_out) {
                output[out_len++] = (uint8_t)((val >> bits) & 0xFF);
            }
            bits -= 8;
        }
    }
    return out_len;
}

static int decode_rom(const char *b64, uint8_t *rom_out, size_t *rom_size) {
    uint8_t buffer[MAX_ROM_SIZE];
    size_t size = base64_decode(b64, buffer, sizeof(buffer));
    if (size < 4 || memcmp(buffer, "8B3D", 4) != 0) {
        return 0;
    }
    memcpy(rom_out, buffer, size);
    *rom_size = size;
    return 1;
}

static void bios_render(BootUi *ui, Framebuffer *fb) {
    framebuffer_clear(fb, 0x000000FF);
    draw_string(fb, 16, 16, kBiosTitle, 0xFFFFFFFF, 0x000000FF);
    draw_string(fb, 16, 32, kHintLine, 0xFFFFFFFF, 0x000000FF);
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "TICKS: %u", ui->ticks);
    draw_string(fb, 16, 48, buffer, 0xFFFFFFFF, 0x000000FF);
}

static void selector_render(BootUi *ui, Framebuffer *fb) {
    framebuffer_clear(fb, 0x000000FF);
    draw_string(fb, 16, 16, kGameSelectorTitle, 0xFFFFFFFF, 0x000000FF);
    for (size_t i = 0; i < sizeof(kGames) / sizeof(kGames[0]); ++i) {
        uint32_t color = (i == ui->selection) ? 0x00FF00FF : 0xFFFFFFFF;
        char line[64];
        snprintf(line, sizeof(line), "> %s", kGames[i].name);
        draw_string(fb, 16, 40 + (int)i * 12, line, color, 0x000000FF);
    }
    draw_string(fb, 16, SCREEN_SIZE - 24, "BOOTING...", 0xFFFFFFFF, 0x000000FF);
}

static void load_selected_game(Vm *vm, BootUi *ui) {
    uint8_t rom[MAX_ROM_SIZE];
    size_t rom_size = 0;
    if (!decode_rom(kGames[ui->selection].b64, rom, &rom_size)) {
        return;
    }
    vm_load_rom(vm, rom, rom_size);
}

static void boot_tick(Vm *vm, BootUi *ui, Framebuffer *fb) {
    ui->ticks++;
    switch (ui->state) {
        case BOOT_BIOS:
            bios_render(ui, fb);
            if (ui->ticks > 180) {
                ui->state = BOOT_SELECTOR;
                ui->ticks = 0;
            }
            break;
        case BOOT_SELECTOR:
            selector_render(ui, fb);
            if (ui->ticks > 120) {
                load_selected_game(vm, ui);
                ui->state = BOOT_RUNNING;
                ui->ticks = 0;
            }
            break;
        case BOOT_RUNNING:
            vm_render_text(vm, fb);
            break;
        default:
            break;
    }
}

static void audio_generate_square(int16_t *samples, size_t count, uint16_t hz, uint32_t sample_rate) {
    static uint32_t phase = 0;
    uint32_t period = sample_rate / (hz ? hz : 1);
    for (size_t i = 0; i < count; ++i) {
        int16_t sample = (phase < period / 2) ? 12000 : -12000;
        samples[i] = sample;
        phase = (phase + 1) % period;
    }
}

int main(void) {
    Vm vm;
    Framebuffer fb;
    BootUi ui = { .state = BOOT_BIOS, .ticks = 0, .selection = 0 };

    vm_reset(&vm);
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
