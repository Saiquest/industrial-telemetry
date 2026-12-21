#include "frame.h"
#include <stdio.h>
#include <time.h>
#include <string.h>

int main(int argc, char **argv)
{
    bool once = argc == 2 && !strcmp(argv[1], "--once");
    bool device = argc == 2 && !strcmp(argv[1], "--device");
    if (argc > 1 && !once && !device)
        return 2;
    Reading r = {0};
    uint8_t bytes[FRAME];
    for (uint16_t seq = 0; ; seq++) {
        if (device) {
            FILE *sensor = fopen("/dev/plant_temp", "r");
            if (!sensor) {
                perror("plant_temp");
                return 1;
            }
            unsigned value;
            int ok = fscanf(sensor, "%u", &value);
            fclose(sensor);
            if (ok != 1 || value > 1500)
                return 1;
            r = sample(seq, value, r.alarm);
        } else {
            r = simulate(seq, r.alarm);
        }
        encode(r, bytes);
        if (fwrite(bytes, 1, FRAME, stdout) != FRAME || fflush(stdout))
            return 1;
        if (once && seq == 5)
            return 0;
        if (!once)
            nanosleep(&(struct timespec){0, 500000000}, NULL);
    }
}
