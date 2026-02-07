#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>

#include "config.h"

typedef struct {
    uint32_t pixels[FRAMEBUFFER_SIZE];
} Framebuffer;

void framebuffer_clear(Framebuffer *fb, uint32_t color);
void framebuffer_put_pixel(Framebuffer *fb, int x, int y, uint32_t color);
void draw_char(Framebuffer *fb, int x, int y, char c, uint32_t fg, uint32_t bg);
void draw_string(Framebuffer *fb, int x, int y, const char *text, uint32_t fg, uint32_t bg);

#endif
