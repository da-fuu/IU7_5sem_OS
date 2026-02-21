#ifndef _BAKERY_H_RPCGEN
#define _BAKERY_H_RPCGEN

#include <rpc/rpc.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CLIENT_COUNT 6

struct BAKERY_RESULT {
    long time;
};
typedef struct BAKERY_RESULT BAKERY_RESULT;

#define BAKERY_PROG 0x20000001
#define BAKERY_VER  1

#define GET_NUMBER  1
#define BAKERY_PROC 2

extern enum clnt_stat get_number_1(void *argp, int *clnt_res, CLIENT *clnt);
extern enum clnt_stat bakery_proc_1(int *argp, struct BAKERY_RESULT *clnt_res, CLIENT *clnt);

extern bool_t get_number_1_svc(void *argp, int *result, struct svc_req *rqstp);
extern bool_t bakery_proc_1_svc(int *argp, struct BAKERY_RESULT *result, struct svc_req *rqstp);

extern bool_t xdr_BAKERY_RESULT(XDR *xdrs, BAKERY_RESULT *objp);

extern int bakery_prog_1_freeresult(SVCXPRT *transp, xdrproc_t xdr_result, caddr_t result);

#ifdef __cplusplus
}
#endif

#endif