#include "buffer/buffer_internal.h"

static void vmnl_net_buffer_ring_reverse(uint8_t *bytes, size_t nbytes)
{
    uint8_t byte;

    for (size_t it = 0; it < nbytes / 2; it++) {
        byte = bytes[it];
        bytes[it] = bytes[nbytes - 1 - it];
        bytes[nbytes - 1 - it] = byte;
    }
}

bool vmnl_net_buffer_ring_make_contiguous(VmnlNetBuffer *buffer, size_t nbytes)
{
    struct VmnlNetBufferContiguous *ring_buffer = (struct VmnlNetBufferContiguous *) buffer;

    if (nbytes > buffer->capacity - ring_buffer->offset) {
        vmnl_net_buffer_ring_reverse(ring_buffer->pointer, ring_buffer->offset);
        vmnl_net_buffer_ring_reverse(ring_buffer->pointer + ring_buffer->offset, buffer->capacity - ring_buffer->offset);
        vmnl_net_buffer_ring_reverse(ring_buffer->pointer, buffer->capacity);
        ring_buffer->offset = 0;
    }
    return true;
}
