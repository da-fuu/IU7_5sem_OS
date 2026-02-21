#include "bakery.h"

bool_t
xdr_BAKERY_RESULT(XDR *xdrs, BAKERY_RESULT *objp)
{
    if (!xdr_long(xdrs, &objp->time))
        return FALSE;
    return TRUE;
}