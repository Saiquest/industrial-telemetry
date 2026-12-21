#include "frame.h"
#include <stdio.h>

int main(void)
{
    Decoder d = {0};
    Reading r;
    int c;
    while ((c = getchar()) != EOF) {
        if (feed(&d, c, &r)) {
            printf("%u %u.%u C %s\n", (unsigned)r.sequence, r.temp_dC / 10,
                   r.temp_dC % 10, r.alarm ? "HIGH" : "OK");
            fflush(stdout);
        }
    }
    fprintf(stderr, "Rejected candidates: %u\n", d.rejected);
    return ferror(stdin) != 0;
}
