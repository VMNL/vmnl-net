#include "buffer/buffer_internal.h"

struct VmnlNetBufferSpan vmnl_net_buffer_ring_spans(const VmnlNetBuffer *buffer, size_t index, size_t nbytes, struct VmnlNetBufferSpan *span)
{
    uint8_t *pointer = ((const struct VmnlNetBufferContiguous *) buffer)->pointer;
    size_t span_size;

    if (index >= buffer->capacity) {
        *span = (struct VmnlNetBufferSpan) {.data = pointer, .size = 0};
        return (struct VmnlNetBufferSpan) {.data = pointer + (index - buffer->capacity), .size = nbytes};
    }
    span_size = (index + nbytes <= buffer->capacity) ? nbytes : buffer->capacity - index;
    *span = (struct VmnlNetBufferSpan) {.data = pointer, .size = nbytes - span_size};
    return (struct VmnlNetBufferSpan) {.data = pointer + index, .size = span_size};
}
