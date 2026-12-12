#include "buffer/buffer_internal.h"

struct VmnlNetBufferChunk *vmnl_net_buffer_chunked_writing_chunk(struct VmnlNetBufferChunked *buffer)
{
    if (buffer->commit_tail == NULL && buffer->base.capacity != 0) {
        return VMNL_NET_LIST_FRONT(&buffer->chunks, struct VmnlNetBufferChunk, link);
    }
    return buffer->commit_tail;
}
