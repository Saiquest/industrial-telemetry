#ifndef FRAME_H
#define FRAME_H
#include "plant.h"
enum { FRAME = 9 };
typedef struct {
    uint8_t bytes[FRAME];
    size_t used;
    unsigned rejected;
} Decoder;
void encode(Reading r, uint8_t out[FRAME]);
bool feed(Decoder *d, uint8_t byte, Reading *result);
#endif
