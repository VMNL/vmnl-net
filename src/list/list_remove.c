#include "list/list_internal.h"

void vmnl_net_list_remove(struct VmnlNetListLink *link)
{
    link->prev->next = link->next;
    link->next->prev = link->prev;
    vmnl_net_list_init(link);
}
