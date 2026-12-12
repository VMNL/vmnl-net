#include "error/error_internal.h"

void vmnl_net_error_set(VmnlNetError *error, VmnlNetError value)
{
    if (error == NULL) {
        return;
    }
    *error = value;
}
