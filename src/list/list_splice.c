#include "list/list_internal.h"

void vmnl_net_list_splice(struct VmnlNetListLink *head, struct VmnlNetListLink *other)
{
    other->next->prev = head->prev;
    head->prev->next = other->next;
    other->prev->next = head;
    head->prev = other->prev;
    vmnl_net_list_init(other);
}
