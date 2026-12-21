#include "plant.h"

/* CRC-16/CCITT-FALSE */
uint16_t crc16(const uint8_t *data, size_t n)
{
    uint16_t crc = 0xffff;
    while (n--) {
        crc ^= (uint16_t)*data++ << 8;
        for (unsigned i = 0; i < 8; i++)
            crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0));
    }
    return crc;
}

Reading sample(uint16_t sequence, uint16_t temp_dC, bool previous)
{
    bool high = temp_dC >= 800 || (previous && temp_dC > 750);
    return (Reading){sequence, temp_dC, high};
}

Reading simulate(uint16_t sequence, bool previous)
{
    static const uint16_t cycle[] = {720, 780, 800, 830, 780, 750};
    return sample(sequence, cycle[sequence % 6], previous);
}
