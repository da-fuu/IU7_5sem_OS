#include "bakery.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <rpc/pmap_clnt.h>
#include <sys/socket.h>
#include <netinet/in.h>

typedef struct {
    struct svc_req rqstp_copy;
    SVCXPRT *transp;
} thread_data_t;

static void *get_number_worker(void *ptr)
{
    thread_data_t *td = (thread_data_t *)ptr;

    int result = 0;
    bool_t ok = get_number_1_svc(NULL, &result, &td->rqstp_copy);

    if (ok && !svc_sendreply(td->transp, (xdrproc_t)xdr_int, (char *)&result)) {
        svcerr_systemerr(td->transp);
    }

    (void)bakery_prog_1_freeresult(td->transp, (xdrproc_t)xdr_int, (caddr_t)&result);

    free(td);
    return NULL;
}

static void
bakery_prog_1(struct svc_req *rqstp, register SVCXPRT *transp)
{
    union {
        int bakery_proc_1_arg;
    } argument;

    union {
        int get_number_1_res;
        struct BAKERY_RESULT bakery_proc_1_res;
    } result;

    xdrproc_t _xdr_argument = NULL;
    xdrproc_t _xdr_result   = NULL;

    switch (rqstp->rq_proc) {
    case NULLPROC:
        (void)svc_sendreply(transp, (xdrproc_t)xdr_void, (char *)NULL);
        return;

    case GET_NUMBER:
        _xdr_argument = (xdrproc_t)xdr_void;
        _xdr_result   = (xdrproc_t)xdr_int;

#if defined(ASYNC_GET_NUMBER) && (ASYNC_GET_NUMBER == 1)
        {
            thread_data_t *td = (thread_data_t *)malloc(sizeof(thread_data_t));
            if (!td) {
                svcerr_systemerr(transp);
                return;
            }
            td->rqstp_copy = *rqstp;
            td->transp = transp;

            pthread_t th;
            pthread_attr_t attr;
            pthread_attr_init(&attr);
            pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

            if (pthread_create(&th, &attr, get_number_worker, td) != 0) {
                pthread_attr_destroy(&attr);
                free(td);
                svcerr_systemerr(transp);
                return;
            }
            pthread_attr_destroy(&attr);
            return;
        }
#else
        {
            bool_t ok = get_number_1_svc(NULL, &result.get_number_1_res, rqstp);

            if (ok && !svc_sendreply(transp, _xdr_result, (char *)&result)) {
                svcerr_systemerr(transp);
            }

            (void)bakery_prog_1_freeresult(transp, _xdr_result, (caddr_t)&result);
            return;
        }
#endif

    case BAKERY_PROC:
        _xdr_argument = (xdrproc_t)xdr_int;
        _xdr_result   = (xdrproc_t)xdr_BAKERY_RESULT;
        break;

    default:
        svcerr_noproc(transp);
        return;
    }

    memset((char *)&argument, 0, sizeof(argument));
    if (!svc_getargs(transp, _xdr_argument, (caddr_t)&argument)) {
        svcerr_decode(transp);
        return;
    }

    bool_t ok = bakery_proc_1_svc(&argument.bakery_proc_1_arg, &result.bakery_proc_1_res, rqstp);

    if (ok && !svc_sendreply(transp, _xdr_result, (char *)&result)) {
        svcerr_systemerr(transp);
    }

    if (!svc_freeargs(transp, _xdr_argument, (caddr_t)&argument)) {
        fprintf(stderr, "errorfreeargs\n");
        exit(1);
    }

    (void)bakery_prog_1_freeresult(transp, _xdr_result, (caddr_t)&result);
}

int
main(int argc, char **argv)
{
    (void)argc; (void)argv;

    SVCXPRT *transp;

    pmap_unset(BAKERY_PROG, BAKERY_VER);

    transp = svctcp_create(RPC_ANYSOCK, 0, 0);
    if (!transp) {
        fprintf(stderr, "errortcp\n");
        exit(1);
    }
    if (!svc_register(transp, BAKERY_PROG, BAKERY_VER, bakery_prog_1, IPPROTO_TCP)) {
        fprintf(stderr, "errorregtcp\n");
        exit(1);
    }

    svc_run();
    fprintf(stderr, "svcrun\n");
    exit(1);
}