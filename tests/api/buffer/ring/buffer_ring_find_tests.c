#include "../buffer_tests.h"

BUFFER_FIXTURE_F(vmnl_net_buffer_ring_find, VMNL_NET_BUFFER_RING, 8)

UTEST_F(vmnl_net_buffer_ring_find, finds_sequence_across_end_of_block)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "abcdef"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 4, NULL));
    ASSERT_TRUE(append(utest_fixture->buffer, "ghijk"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "hij", 0, 3, &position));
    EXPECT_EQ(position, (size_t) 3);
}

UTEST_F(vmnl_net_buffer_ring_find, finds_sequence_after_end_of_block)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "abcdef"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 4, NULL));
    ASSERT_TRUE(append(utest_fixture->buffer, "ghijk"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "jk", 0, 2, &position));
    EXPECT_EQ(position, (size_t) 5);
}
