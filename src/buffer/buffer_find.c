#include "buffer/buffer_internal.h"

#include <string.h>

static bool vmnl_net_buffer_equals(const VmnlNetBuffer *buffer, size_t offset, const uint8_t *bytes, size_t nbytes)
{
    VmnlNetBufferView view;
    size_t ncompared;

    while (nbytes > 0) {
        (void) vmnl_net_buffer_data(buffer, offset, &view, &(size_t) {1});
        ncompared = (view.size < nbytes) ? view.size : nbytes;
        if (memcmp(view.data, bytes, ncompared) != 0) {
            return false;
        }
        bytes += ncompared;
        nbytes -= ncompared;
        offset += ncompared;
    }
    return true;
}

bool vmnl_net_buffer_find(const VmnlNetBuffer *buffer, const void *bytes, size_t offset, size_t nbytes, size_t *position)
{
    const uint8_t *sequence = bytes;
    VmnlNetBufferView view;
    const uint8_t *cursor;
    const uint8_t *match;
    size_t last;

    if (offset > buffer->size || nbytes > buffer->size - offset) {
        return false;
    }
    if (nbytes == 0) {
        *position = offset;
        return true;
    }
    last = buffer->size - nbytes;
    while (offset <= last) {
        (void) vmnl_net_buffer_data(buffer, offset, &view, &(size_t) {1});
        cursor = view.data;
        while ((match = memchr(cursor, sequence[0], (size_t) (view.data + view.size - cursor))) != NULL) {
            if (offset + (size_t) (match - view.data) > last) {
                return false;
            }
            if (vmnl_net_buffer_equals(buffer, offset + (size_t) (match - view.data), sequence, nbytes) == true) {
                *position = offset + (size_t) (match - view.data);
                return true;
            }
            cursor = match + 1;
        }
        offset += view.size;
    }
    return false;
}
