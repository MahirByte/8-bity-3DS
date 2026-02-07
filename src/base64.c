#include "base64.h"

static int base64_value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

size_t base64_decode(const char *input, uint8_t *output, size_t max_out) {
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
