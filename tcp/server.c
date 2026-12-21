#include "frame.h"
#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static void fail(const char *what)
{
    perror(what);
    exit(1);
}

static long long now_ms(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t))
        fail("clock");
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

/* One unsolicited line per connection. Bound the time spent on a slow peer. */
static void respond(int peer, const char *line, size_t length)
{
    struct timeval timeout = {0, 100000};
    if (setsockopt(peer, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout))
        return;
    while (length) {
        ssize_t sent = send(peer, line, length, MSG_NOSIGNAL);
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0)
            return;
        line += sent;
        length -= (size_t)sent;
    }
}

int main(int argc, char **argv)
{
    long port = 9090;
    if (argc == 2) {
        char *end;
        port = strtol(argv[1], &end, 10);
        if (!*argv[1] || *end || port < 0 || port > 65535)
            return 2;
    } else if (argc != 1)
        return 2;

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0)
        fail("socket");
    int on = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on))
        fail("reuse");
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_port = htons(port),
                               .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t size = sizeof addr;
    if (bind(listener, (struct sockaddr *)&addr, size) || listen(listener, 8) ||
        getsockname(listener, (struct sockaddr *)&addr, &size))
        fail("listen");
    printf("%u\n", ntohs(addr.sin_port));
    fflush(stdout);

    struct pollfd fds[] = {{STDIN_FILENO, POLLIN, 0}, {listener, POLLIN, 0}};
    Decoder decoder = {0};
    Reading r = {0};
    long long updated = -1;
    for (;;) {
        if (poll(fds, 2, -1) < 0) {
            if (errno == EINTR)
                continue;
            fail("poll");
        }
        if (fds[0].revents) {
            uint8_t buf[256];
            ssize_t n = read(0, buf, sizeof buf);
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                fail("input");
            }
            if (!n)
                fds[0].fd = -1;
            for (ssize_t i = 0; i < n; i++)
                if (feed(&decoder, buf[i], &r))
                    updated = now_ms();
        }
        if (fds[1].revents & POLLIN) {
            int peer = accept(listener, NULL, NULL);
            if (peer < 0) {
                if (errno == EINTR || errno == ECONNABORTED)
                    continue;
                fail("accept");
            }
            char line[128];
            int n;
            if (updated < 0)
                n = snprintf(line, sizeof line, "NO_DATA\n");
            else
                n = snprintf(line, sizeof line, "%s seq=%u temp_dC=%u alarm=%d rejected=%u\n",
                             now_ms() - updated >= 1500 ? "STALE" : "LIVE",
                             (unsigned)r.sequence, (unsigned)r.temp_dC, r.alarm, decoder.rejected);
            if (n > 0 && (size_t)n < sizeof line)
                respond(peer, line, (size_t)n);
            close(peer);
        }
    }
}
