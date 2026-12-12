#include "list/list_internal.h"

size_t vmnl_net_list_size(const struct VmnlNetListLink *head)
{
    size_t size = 0;

    for (const struct VmnlNetListLink *link = head->next; link != head; link = link->next) {
        size++;
    }
    return size;
}
