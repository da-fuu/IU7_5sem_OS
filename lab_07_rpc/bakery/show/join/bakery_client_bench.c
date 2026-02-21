#include "bakery.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

static long long mono_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (long long)ts.tv_sec * 1000000000LL + (long long)ts.tv_nsec;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Usage: %s host [id]\n", argv[0]);
        return 1;
    }

    char *host = argv[1];
    int client_id = (argc >= 3) ? atoi(argv[2]) : (int)getpid();
    (void)client_id; 

    CLIENT *clnt = clnt_create(host, BAKERY_PROG, BAKERY_VER, "tcp");
    if (!clnt) {
        clnt_pcreateerror(host);
        return 1;
    }

    int ticket = -1;

    long long t0 = mono_ns();
    enum clnt_stat st = get_number_1(NULL, &ticket, clnt);
    long long t1 = mono_ns();

    if (st != RPC_SUCCESS) {
        clnt_perror(clnt, "GET_NUMBER failed");
        clnt_destroy(clnt);
        return 1;
    }

    printf("ticket=%d latency=%.3f ms\n", ticket, (double)(t1 - t0)/1e6);

    clnt_destroy(clnt);
    return 0;
}
