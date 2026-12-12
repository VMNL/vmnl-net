#include "list/list_internal.h"

void vmnl_net_list_init(struct VmnlNetListLink *head)
{
    head->prev = head;
    head->next = head;
}
