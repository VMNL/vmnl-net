#include "list/list_internal.h"

void vmnl_net_list_insert_before(struct VmnlNetListLink *position, struct VmnlNetListLink *link)
{
    link->prev = position->prev;
    link->next = position;
    position->prev->next = link;
    position->prev = link;
}
