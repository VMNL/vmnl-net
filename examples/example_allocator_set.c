#include <vmnl/net/allocator.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/error.h>

#include <stdio.h>
#include <stdlib.h>

// Blocks allocated and not released yet.
static size_t nblocks = 0;

static void *counting_allocate(size_t size)
{
    void *pointer = malloc(size);

    // A failed allocation returns NULL, which holds no block.
    if (pointer != NULL) {
        nblocks++;
    }
    return pointer;
}

static void *counting_reallocate(void *pointer, size_t size)
{
    void *result = realloc(pointer, size);

    // realloc() allocates a new block when the pointer is NULL.
    if (pointer == NULL && result != NULL) {
        nblocks++;
    }
    return result;
}

static void counting_deallocate(void *pointer)
{
    // free() accepts NULL, which releases no block.
    if (pointer != NULL) {
        nblocks--;
    }
    free(pointer);
}

int main(void)
{
    //! [set]
    // We replace the allocator before any other call, as the new one would free the objects of the previous one.
    vmnl_net_allocator_set(counting_allocate, counting_reallocate, counting_deallocate);
    //! [set]

    VmnlNetError error;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_FLAT, 64, &error);

    if (buffer == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }
    printf("%zu blocks allocated\n", nblocks);

    // Destroying the buffer releases every block it allocated.
    vmnl_net_buffer_destroy(buffer);
    printf("%zu blocks left\n", nblocks); // 0
    return nblocks != 0;
}
