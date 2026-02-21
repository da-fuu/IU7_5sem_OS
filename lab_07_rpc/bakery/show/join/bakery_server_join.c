#include "bakery.h"

#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <rpc/rpc.h>
#include <stdint.h>
#include <stdlib.h>

#ifndef GET_WORK_USEC
#define GET_WORK_USEC 50000
#endif

#ifndef SERVICE_USEC
#define SERVICE_USEC 100000
#endif

static int client_num = 0;

static int current_ticket = 0;

typedef struct {
    int ticket;
} join_worker_ret_t;

static void *join_worker(void *arg)
{
    (void)arg;

    usleep(GET_WORK_USEC);

    join_worker_ret_t *ret = (join_worker_ret_t *)malloc(sizeof(join_worker_ret_t));
    if (!ret) return NULL;

    ret->ticket = client_num++;
    return ret;
}

bool_t
get_number_1_svc(void *argp, int *result, struct svc_req *rqstp)
{
    (void)argp;
    (void)rqstp;

    pthread_t th;
    if (pthread_create(&th, NULL, join_worker, NULL) != 0) {
        return FALSE;
    }

    void *pret = NULL;
    if (pthread_join(th, &pret) != 0 || pret == NULL) {
        return FALSE;
    }

    join_worker_ret_t *jr = (join_worker_ret_t *)pret;
    *result = jr->ticket;
    free(jr);

    return TRUE;
}

bool_t
bakery_proc_1_svc(int *argp, struct BAKERY_RESULT *result, struct svc_req *rqstp)
{
    (void)rqstp;

    const int ticket = *argp;
    result->time = 0;

    if (ticket != current_ticket) {
        return TRUE;
    }

    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
        result->time = (long)ts.tv_nsec;
    }

    usleep(SERVICE_USEC);
    current_ticket++;

    return TRUE;
}

int
bakery_prog_1_freeresult(SVCXPRT *transp, xdrproc_t xdr_result, caddr_t res)
{
    (void)transp;
    xdr_free(xdr_result, res);
    return 1;
}