#include "list/list_internal.h"

void vmnl_net_list_rotate_left(struct VmnlNetListLink *head)
{
    struct VmnlNetListLink *first = head->next;

    vmnl_net_list_remove(first);
    vmnl_net_list_push_back(head, first);
}
