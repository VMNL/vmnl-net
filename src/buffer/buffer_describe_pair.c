#include "buffer/buffer_internal.h"

size_t vmnl_net_buffer_describe_pair(struct VmnlNetBufferSpan span, struct VmnlNetBufferSpan other, size_t view_limit, VmnlNetBufferView *views, size_t *nviews)
{
    size_t capacity = *nviews;
    size_t described_bytes = vmnl_net_buffer_describe(span.data, span.size, view_limit, views, nviews);
    size_t left_views = capacity - *nviews;

    if (left_views == 0 || other.size == 0) {
        return described_bytes;
    }
    described_bytes += vmnl_net_buffer_describe(other.data, other.size, view_limit, views + *nviews, &left_views);
    *nviews += left_views;
    return described_bytes;
}
