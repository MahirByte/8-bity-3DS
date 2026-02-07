#include "framebuffer.h"

#include "../third_party/font8x8_basic.h"

void framebuffer_clear(Framebuffer *fb, uint32_t color) {
    for (size_t i = 0; i < FRAMEBUFFER_SIZE; ++i) {
        fb->pixels[i] = color;
    }
}

void framebuffer_put_pixel(Framebuffer *fb, int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= SCREEN_SIZE || y >= SCREEN_SIZE) {
        return;
    }
    fb->pixels[y * SCREEN_SIZE + x] = color;
}

void draw_char(Framebuffer *fb, int x, int y, char c, uint32_t fg, uint32_t bg) {
    const uint8_t *glyph = font8x8_basic[(uint8_t)c];
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            uint8_t mask = 1u << col;
            uint32_t color = (glyph[row] & mask) ? fg : bg;
            framebuffer_put_pixel(fb, x + col, y + row, color);
        }
    }
}

void draw_string(Framebuffer *fb, int x, int y, const char *text, uint32_t fg, uint32_t bg) {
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
