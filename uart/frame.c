#include "frame.h"
#include <string.h>

static void put16(uint8_t *p, uint16_t value)
{
    p[0] = value >> 8;
    p[1] = value & 255;
}

static uint16_t get16(const uint8_t *p)
{
    return ((uint16_t)p[0] << 8) | p[1];
}

void encode(Reading r, uint8_t out[FRAME])
{
    out[0] = 0xa5;
    out[1] = 0x5a;
    put16(out + 2, r.sequence);
    put16(out + 4, r.temp_dC);
    out[6] = r.alarm;
    put16(out + 7, crc16(out, 7));
}

bool feed(Decoder *d, uint8_t byte, Reading *result)
{
    uint8_t *b = d->bytes;
    b[d->used++] = byte;
    if (d->used < FRAME)
        return false;
    if (b[0] == 0xa5 && b[1] == 0x5a) {
        if (b[6] <= 1 && get16(b + 7) == crc16(b, 7)) {
            *result = (Reading){get16(b + 2), get16(b + 4), b[6]};
            d->used = 0;
            return true;
        }
        d->rejected++;
    }
    /* Slide one byte so an overlapping sync word survives a dropped byte. */
    memmove(b, b + 1, FRAME - 1);
    d->used--;
    return false;
}
