#include "buffer/buffer_internal.h"

size_t vmnl_net_buffer_count_views(size_t nbytes, size_t view_limit)
{
    if (nbytes <= view_limit) {
        return 1;
    }
    return (nbytes / view_limit) + (nbytes % view_limit > 0);
}
