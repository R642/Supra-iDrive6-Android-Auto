// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
// A phone that keeps sending but stops reading: the session's replies fill the socket. The session must end within the
// send timeout (NBT_RX_TIMEOUT_S) instead of blocking in send() for good. Built with stub_cryptor.hpp (see Makefile).
#include "aa_session.hpp"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
using namespace nbt;

static volatile int g_ended = 0;
static void onEnded(void*) { __sync_fetch_and_add(&g_ended, 1); }

static double now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    setenv("NBT_RX_TIMEOUT_S", "2", 1);
    AASession s;
    s.setDisconnectCallback(&onEnded, NULL);
    int sv[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    assert(s.start(sv[0]));
    uint8_t version[12];
    size_t got = 0;
    while (got < sizeof(version)) {
        ssize_t r = read(sv[1], version + got, sizeof(version) - got);
        assert(r > 0);
        got += (size_t)r;
    }
    const uint8_t first[6] = { 0, 0x0B, 0, 2, 0x7F, 0x7F };   // one decrypted frame: an established session
    assert(write(sv[1], first, sizeof(first)) == (ssize_t)sizeof(first));

    // PingRequests (control id 11) as fast as the socket takes them, never reading the PingResponses.
    assert(fcntl(sv[1], F_SETFL, fcntl(sv[1], F_GETFL) | O_NONBLOCK) == 0);
    const uint8_t ping[6] = { 0, 0x0B, 0, 2, 0x00, 0x0B };
    uint8_t burst[6 * 512];
    for (size_t i = 0; i < sizeof(burst); i += sizeof(ping)) memcpy(burst + i, ping, sizeof(ping));
    const double t0 = now();
    double stalled_at = 0;
    while (!__sync_fetch_and_add(&g_ended, 0) && now() - t0 < 30.0) {
        ssize_t w = write(sv[1], burst, sizeof(burst));
        if (w < 0) {
            if (errno == EPIPE) break;   // the session shut the socket down
            assert(errno == EAGAIN || errno == EWOULDBLOCK);
            if (!stalled_at) stalled_at = now();
            usleep(20000);
        }
    }
    const double t_end = now();
    for (int i = 0; i < 100 && !__sync_fetch_and_add(&g_ended, 0); ++i) usleep(50000);
    assert(stalled_at > 0);
    assert(__sync_fetch_and_add(&g_ended, 0) == 1);
    assert(!s.isActive());
    printf("send stall: session ended %.1f s after both sides filled up\n", t_end - stalled_at);
    assert(t_end - stalled_at < 6.0);
    close(sv[1]);
    printf("[PASS] send stall\n");
    return 0;
}
