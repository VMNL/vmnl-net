#include "buffer/buffer_internal.h"

#include <string.h>

bool vmnl_net_buffer_chunked_make_contiguous(VmnlNetBuffer *buffer, size_t nbytes)
{
    struct VmnlNetBufferChunked *chunked_buffer = (struct VmnlNetBufferChunked *) buffer;
    struct VmnlNetBufferChunk *previous = VMNL_NET_LIST_FRONT(&chunked_buffer->chunks, struct VmnlNetBufferChunk, link);
    struct VmnlNetBufferChunk *chunk;
    size_t shift = previous->offset;
    size_t nmoved;

    if (nbytes > VMNL_NET_BUFFER_CHUNK_SIZE) {
        return false;
    }
    if (previous->size >= nbytes) {
        return true;
    }
    memmove(previous->bytes, previous->bytes + shift, previous->size);
    previous->offset = 0;
    chunk = VMNL_NET_LIST_ENTRY(previous->link.next, struct VmnlNetBufferChunk, link);
    VMNL_NET_LIST_FOREACH_FROM(chunk, &chunked_buffer->chunks, link)
    {
        if (chunk->size == 0) {
            break;
        }
        nmoved = (chunk->size < shift) ? chunk->size : shift;
        memcpy(previous->bytes + previous->size, chunk->bytes, nmoved);
        previous->size += nmoved;
        chunk->size -= nmoved;
        memmove(chunk->bytes, chunk->bytes + nmoved, chunk->size);
        if (chunk->size > 0) {
            previous = chunk;
        }
    }
    chunked_buffer->commit_tail = previous;
    return true;
}
