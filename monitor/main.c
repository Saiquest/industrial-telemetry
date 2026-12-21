#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include "frame.h"

K_MSGQ_DEFINE(samples, sizeof(Reading), 4, 4);
static atomic_t drops;

static void acquire(void *a, void *b, void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);
    Reading r = {0};
    for (uint16_t seq = 0; ; seq++) {
        r = simulate(seq, r.alarm);
        if (k_msgq_put(&samples, &r, K_NO_WAIT))
            atomic_inc(&drops);
        k_sleep(K_MSEC(500));
    }
}
K_THREAD_DEFINE(sensor, 2048, acquire, NULL, NULL, NULL, 2, 0, 0);

int main(void)
{
    k_thread_priority_set(k_current_get(), 5);
    Reading r;
    uint8_t bytes[FRAME];
    for (;;) {
        if (k_msgq_get(&samples, &r, K_FOREVER))
            continue;
        encode(r, bytes);
        printk("FRAME ");
        for (int i = 0; i < FRAME; i++)
            printk("%02x", (unsigned)bytes[i]);
        printk(" drops=%ld\n", (long)atomic_get(&drops));
    }
    return 0;
}
