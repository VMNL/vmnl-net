/**
 * \file socket_tests.h
 * \brief Helpers shared by the tests of every socket family.
 */

#ifndef VMNL_NET_SOCKET_TESTS_H
#define VMNL_NET_SOCKET_TESTS_H

#include <vmnl/net/buffer.h>
#include <vmnl/net/handle.h>

#include <stdbool.h>
#include <string.h>

#ifdef _WIN32
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <sys/socket.h>
#endif

#define SYSTEM_LINUX   1 /*!< Linux, for a behavior that the documentation gives per system. */
#define SYSTEM_MACOS   2 /*!< macOS, for a behavior that the documentation gives per system. */
#define SYSTEM_WINDOWS 3 /*!< Windows, for a behavior that the documentation gives per system. */

#if defined(_WIN32)
#define CURRENT_SYSTEM SYSTEM_WINDOWS /*!< System running the tests. */
#elif defined(__APPLE__)
#define CURRENT_SYSTEM SYSTEM_MACOS /*!< System running the tests. */
#else
#define CURRENT_SYSTEM SYSTEM_LINUX /*!< System running the tests. */
#endif

#include "utest.h"

/**
 * \brief Checks whether the child processes inherit a socket, which each system reads its own way.
 * \param handle Native handle of the socket.
 * \return true if a child process inherits \p handle, false otherwise.
 */
static inline bool is_inherited(VmnlNetHandle handle)
{
#ifdef _WIN32
    DWORD flags = 0;

    /* NOLINTNEXTLINE(performance-no-int-to-ptr) */
    return GetHandleInformation((HANDLE) handle, &flags) != false && (flags & HANDLE_FLAG_INHERIT) != 0;
#else
    return ((unsigned int) fcntl(handle, F_GETFD) & (unsigned int) FD_CLOEXEC) == 0;
#endif
}

/**
 * \brief Reads an integer option of a system socket.
 * \param handle Native handle of the socket.
 * \param level Level of the option, like SOL_SOCKET.
 * \param name Name of the option, like SO_TYPE.
 * \return Value of the option, -1 on failure.
 */
static inline int socket_option(VmnlNetHandle handle, int level, int name)
{
    int value = 0;
    socklen_t length = sizeof value;

    if (getsockopt(handle, level, name, (char *) &value, &length) != 0) {
        return -1;
    }
    return value;
}

/**
 * \brief Prepares, writes and commits the characters of a string.
 * \param buffer Buffer to write to.
 * \param bytes String to write, without its null character.
 * \return true on success, false otherwise.
 */
static inline bool append(VmnlNetBuffer *buffer, const char *bytes)
{
    size_t nbytes = strlen(bytes);
    VmnlNetBufferView views[8];
    size_t nviews = 8;
    size_t written = 0;
    size_t size;

    if (vmnl_net_buffer_prepare(buffer, nbytes, views, &nviews, NULL) == false) {
        return false;
    }
    for (size_t it = 0; it < nviews && written < nbytes; it++) {
        size = (views[it].size < nbytes - written) ? views[it].size : nbytes - written;
        memcpy(views[it].data, bytes + written, size);
        written += size;
    }
    return vmnl_net_buffer_commit(buffer, nbytes, NULL);
}

/**
 * \brief Checks the stored bytes of a buffer.
 * \param buffer Buffer to read.
 * \param bytes Expected stored bytes, as a string.
 * \return true if the stored bytes are the characters of \p bytes, false otherwise.
 */
static inline bool data_equals(const VmnlNetBuffer *buffer, const char *bytes)
{
    VmnlNetBufferView views[8];
    size_t nviews = 8;
    size_t read = 0;

    if (vmnl_net_buffer_size(buffer) != strlen(bytes) || vmnl_net_buffer_data(buffer, 0, views, &nviews) != strlen(bytes)) {
        return false;
    }
    for (size_t it = 0; it < nviews; it++) {
        if (memcmp(views[it].data, bytes + read, views[it].size) != 0) {
            return false;
        }
        read += views[it].size;
    }
    return true;
}

/**
 * \brief Creates a ring buffer of 4 bytes that stores "x" before its end, so the next bytes wrap around to its start.
 * \return Created buffer, NULL on failure.
 */
static inline VmnlNetBuffer *create_wrapped_ring(void)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_RING, 4, NULL);

    if (buffer == NULL || append(buffer, "xxx") == false || vmnl_net_buffer_consume(buffer, 2, NULL) == false) {
        vmnl_net_buffer_destroy(buffer);
        return NULL;
    }
    return buffer;
}

/**
 * \brief Stores zero bytes.
 * \param buffer Buffer to store into.
 * \param nbytes Bytes to store.
 * \return true on success, false otherwise.
 */
static inline bool store_bytes(VmnlNetBuffer *buffer, size_t nbytes)
{
    VmnlNetBufferView views[8];
    size_t nviews = 8;

    if (vmnl_net_buffer_prepare(buffer, nbytes, views, &nviews, NULL) == false) {
        return false;
    }
    for (size_t it = 0; it < nviews; it++) {
        memset(views[it].data, 0, views[it].size);
    }
    return vmnl_net_buffer_commit(buffer, nbytes, NULL);
}

#endif /* !VMNL_NET_SOCKET_TESTS_H */
