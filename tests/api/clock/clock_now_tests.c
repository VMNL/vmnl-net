#include <vmnl/net/clock.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "utest.h"

UTEST(vmnl_net_clock_now, ticks_forward)
{
    size_t nreads = 100000;
    uint64_t previous = vmnl_net_clock_now();
    uint64_t now;

    for (size_t it = 0; it < nreads; it++) {
        now = vmnl_net_clock_now();
        ASSERT_GE(now, previous);
        previous = now;
    }
}

UTEST(vmnl_net_clock_now, advances_by_slept_time)
{
    uint64_t previous = vmnl_net_clock_now();

#ifdef _WIN32
    Sleep(1000);
#else
    sleep(1);
#endif
    EXPECT_GE(vmnl_net_clock_now() - previous, VMNL_NET_NANOSECONDS_PER_SECOND);
}
