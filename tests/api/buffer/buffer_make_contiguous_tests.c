#include "buffer_tests.h"

BUFFER_FIXTURE_I(vmnl_net_buffer_make_contiguous, types, 16)

UTEST_I(vmnl_net_buffer_make_contiguous, describes_first_bytes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 3, &view, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(view.size, (VmnlNetBufferViewSize) 3);
    EXPECT_EQ(memcmp(view.data, "hel", 3), 0);
}

UTEST_I(vmnl_net_buffer_make_contiguous, describes_every_stored_byte, NTYPES)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 5, &view, NULL));
    EXPECT_EQ(view.size, (VmnlNetBufferViewSize) 5);
    EXPECT_EQ(memcmp(view.data, "hello", 5), 0);
}

UTEST_I(vmnl_net_buffer_make_contiguous, keeps_stored_bytes, NTYPES)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 3, &view, NULL));
    EXPECT_TRUE(data_equals(utest_fixture->buffer, "hello"));
}

UTEST_I(vmnl_net_buffer_make_contiguous, rejects_zero_bytes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBufferView view = {.data = NULL, .size = 42};

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 0, &view, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    EXPECT_EQ(view.data, NULL);
    EXPECT_EQ(view.size, (VmnlNetBufferViewSize) 42);
}

UTEST_I(vmnl_net_buffer_make_contiguous, rejects_more_than_stored_bytes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBufferView view = {.data = NULL, .size = 42};

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 6, &view, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    EXPECT_EQ(view.data, NULL);
    EXPECT_EQ(view.size, (VmnlNetBufferViewSize) 42);
}

UTEST_I(vmnl_net_buffer_make_contiguous, accepts_null_error, NTYPES)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 5, &view, NULL));
    EXPECT_FALSE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 6, &view, NULL));
}
