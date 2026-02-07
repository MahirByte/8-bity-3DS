#include "boot_ui.h"

#include <stdio.h>
#include <string.h>

#include "base64.h"
#include "config.h"

static const char *kGameSelectorTitle = "GAME SELECTOR";
static const char *kBiosTitle = "8-BITY BIOS";
static const char *kHintLine = "AUTO-BOOT IN 3 SECONDS";

static const GameEntry kGames[] = {
    {
        .name = "DEMO PONG",
        .b64 = "OEIzRBAAUhIAAJAQAEUSAAGQEABBEgACkBAARBIAA5AQAFkSAASQ/w==",
    },
};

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

void boot_init(BootUi *ui) {
    ui->state = BOOT_BIOS;
    ui->ticks = 0;
    ui->selection = 0;
}

void boot_tick(Vm *vm, BootUi *ui, Framebuffer *fb) {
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
