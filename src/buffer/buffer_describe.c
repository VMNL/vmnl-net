#include "buffer/buffer_internal.h"

size_t vmnl_net_buffer_describe(uint8_t *data, size_t nbytes, size_t view_limit, VmnlNetBufferView *views, size_t *nviews)
{
    size_t written_views = 0;
    size_t described_bytes = 0;
    size_t size;

    if (nbytes <= view_limit) {
        views[0].data = data;
        views[0].size = (VmnlNetBufferViewSize) nbytes;
        *nviews = 1;
        return nbytes;
    }
    while (described_bytes < nbytes && written_views < *nviews) {
        size = nbytes - described_bytes;
        views[written_views].data = data + described_bytes;
        views[written_views].size = (VmnlNetBufferViewSize) ((size < view_limit) ? size : view_limit);
        described_bytes += views[written_views].size;
        written_views++;
    }
    *nviews = written_views;
    return described_bytes;
}
