#include "error/error_internal.h"
#include "socket/socket_internal.h"

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters) */
bool vmnl_net_socket_prepare(VmnlNetBuffer *buffer, size_t nrequested, size_t nrequired, size_t limit, VmnlNetBufferView *views, size_t *nviews, VmnlNetError *error)
{
    size_t nbytes;

    if (vmnl_net_buffer_size(buffer) > limit || limit - vmnl_net_buffer_size(buffer) < nrequired) {
        vmnl_net_error_set(error, VMNL_NET_ENOBUFS);
        return false;
    }
    nbytes = limit - vmnl_net_buffer_size(buffer);
    if (nrequested > nbytes) {
        nrequested = nbytes;
    }
    if (vmnl_net_buffer_prepare(buffer, nrequested, views, nviews, error) == false) {
        return false;
    }
    for (size_t it = 0; it < *nviews; it++) {
        if (views[it].size >= nbytes) {
            views[it].size = (VmnlNetBufferViewSize) nbytes;
            *nviews = it + 1;
            break;
        }
        nbytes -= views[it].size;
    }
    return true;
}
