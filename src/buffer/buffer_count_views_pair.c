#include "buffer/buffer_internal.h"

size_t vmnl_net_buffer_count_views_pair(size_t span_size, size_t nbytes, size_t view_limit)
{
    if (nbytes <= span_size) {
        return vmnl_net_buffer_count_views(nbytes, view_limit);
    }
    return vmnl_net_buffer_count_views(span_size, view_limit) + vmnl_net_buffer_count_views(nbytes - span_size, view_limit);
}
