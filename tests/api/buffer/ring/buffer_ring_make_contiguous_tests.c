#include "../buffer_tests.h"

BUFFER_FIXTURE_F(vmnl_net_buffer_ring_make_contiguous, VMNL_NET_BUFFER_RING, 8)

UTEST_F(vmnl_net_buffer_ring_make_contiguous, describes_wrapped_bytes_with_one_view)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(append(utest_fixture->buffer, "abcdef"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 4, NULL));
    ASSERT_TRUE(append(utest_fixture->buffer, "ghijk"));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 7, &view, NULL));
    EXPECT_EQ(view.size, (VmnlNetBufferViewSize) 7);
    EXPECT_EQ(memcmp(view.data, "efghijk", 7), 0);
}

UTEST_F(vmnl_net_buffer_ring_make_contiguous, keeps_free_space_after_rotation)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(append(utest_fixture->buffer, "abcdef"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 4, NULL));
    ASSERT_TRUE(append(utest_fixture->buffer, "ghijk"));
    ASSERT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 5, &view, NULL));
    EXPECT_TRUE(append(utest_fixture->buffer, "l"));
    EXPECT_TRUE(data_equals(utest_fixture->buffer, "efghijkl"));
}

UTEST_F(vmnl_net_buffer_ring_make_contiguous, keeps_bytes_in_place_before_end_of_block)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};
    const uint8_t *start;

    ASSERT_TRUE(append(utest_fixture->buffer, "abcdef"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 4, NULL));
    ASSERT_TRUE(append(utest_fixture->buffer, "ghijk"));
    start = data_start(utest_fixture->buffer);
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 4, &view, NULL));
    EXPECT_EQ((const uint8_t *) view.data, start);
    EXPECT_EQ(memcmp(view.data, "efgh", 4), 0);
}
