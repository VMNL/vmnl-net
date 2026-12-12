#include "utest.h"

UTEST_STATE();

/* utest returns the number of failed tests, which the exit status reads modulo 256, so 256 failures would pass. */
int main(int argc, const char *const argv[])
{
    return utest_main(argc, argv) != 0;
}
