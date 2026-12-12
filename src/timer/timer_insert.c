#include "timer/timer_internal.h"

void vmnl_net_timer_insert(struct VmnlNetListLink *active_timers, VmnlNetTimer *timer)
{
    VmnlNetTimer *other;

    VMNL_NET_LIST_FOREACH_REVERSE(other, active_timers, link)
    {
        if (other->deadline <= timer->deadline) {
            vmnl_net_list_insert_after(&other->link, &timer->link);
            return;
        }
    }
    vmnl_net_list_push_front(active_timers, &timer->link);
}
