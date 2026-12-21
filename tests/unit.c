#include "frame.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(crc16((const uint8_t *)"123456789", 9) == 0x29b1);
    assert(sample(0, 800, false).alarm);
    assert(!sample(0, 750, true).alarm);
    assert(sample(0, 780, true).alarm && !sample(0, 780, false).alarm);

    uint8_t bytes[FRAME];
    encode((Reading){65535, 810, true}, bytes);
    for (int bit = 0; bit < FRAME * 8; bit++) {
        Decoder d = {0};
        Reading r;
        for (int i = 0; i < FRAME; i++)
            assert(!feed(&d, bytes[i] ^ (i == bit / 8 ? 1 << (bit % 8) : 0), &r));
        for (int i = 0; i < FRAME; i++)
            assert(feed(&d, bytes[i], &r) == (i == FRAME - 1));
        assert(r.sequence == 65535 && r.temp_dC == 810 && r.alarm);
    }
    puts("PASS CRC, hysteresis, 72 one-bit errors and recovery");
}
