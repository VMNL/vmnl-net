#include "list/list_internal.h"

void vmnl_net_list_insert_after(struct VmnlNetListLink *position, struct VmnlNetListLink *link)
{
    link->prev = position;
    link->next = position->next;
    position->next->prev = link;
    position->next = link;
}
