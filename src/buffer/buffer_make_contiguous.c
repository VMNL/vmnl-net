#include "buffer/buffer_internal.h"
#include "error/error_internal.h"

bool vmnl_net_buffer_make_contiguous(VmnlNetBuffer *buffer, size_t nbytes, VmnlNetBufferView *view, VmnlNetError *error)
{
    size_t nviews = 1;

    if (nbytes == 0 || nbytes > buffer->size) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return false;
    }
#ifdef _WIN32
    if (nbytes > VMNL_NET_BUFFER_VIEW_SIZE_MAX) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return false;
    }
#endif
    if (buffer->ops->make_contiguous != NULL && buffer->ops->make_contiguous(buffer, nbytes) == false) {
        vmnl_net_error_set(error, VMNL_NET_ENOBUFS);
        return false;
    }
    (void) buffer->ops->data(buffer, 0, view, &nviews);
    view->size = (VmnlNetBufferViewSize) nbytes;
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
