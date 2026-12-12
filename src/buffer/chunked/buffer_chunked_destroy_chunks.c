#include "buffer/buffer_internal.h"

void vmnl_net_buffer_chunked_destroy_chunks(struct VmnlNetListLink *head)
{
    struct VmnlNetBufferChunk *chunk;

    VMNL_NET_LIST_FOREACH(chunk, head, link)
    {
        vmnl_net_allocator.deallocate(chunk);
    }
}
