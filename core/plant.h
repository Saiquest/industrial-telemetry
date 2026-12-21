#ifndef PLANT_H
#define PLANT_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

uint16_t crc16(const uint8_t *data, size_t n);

typedef struct {
    uint16_t sequence, temp_dC;
    bool alarm;
} Reading;

Reading sample(uint16_t sequence, uint16_t temp_dC, bool previous);
Reading simulate(uint16_t sequence, bool previous);
#endif
