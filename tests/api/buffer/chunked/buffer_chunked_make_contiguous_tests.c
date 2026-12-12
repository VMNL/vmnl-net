#include "../buffer_tests.h"

BUFFER_FIXTURE_F(vmnl_net_buffer_chunked_make_contiguous, VMNL_NET_BUFFER_CHUNKED, 0)

UTEST_F(vmnl_net_buffer_chunked_make_contiguous, moves_last_chunk_into_first_one)
{
    VmnlNetBufferView views[2];
    size_t nviews = 2;

    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 2));
    ASSERT_TRUE(append(utest_fixture->buffer, "12abc"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 2, NULL));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 5, &views[0], NULL));
    EXPECT_EQ(memcmp(views[0].data, "12abc", 5), 0);
    EXPECT_EQ(vmnl_net_buffer_data(utest_fixture->buffer, 0, views, &nviews), (size_t) 5);
    EXPECT_EQ(nviews, (size_t) 1);
}

UTEST_F(vmnl_net_buffer_chunked_make_contiguous, moves_last_chunk_before_empty_chunk)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE));
    ASSERT_TRUE(append(utest_fixture->buffer, "abc"));
    ASSERT_TRUE(vmnl_net_buffer_resize(utest_fixture->buffer, 3 * VMNL_NET_BUFFER_CHUNK_SIZE, NULL));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 2, NULL));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 5, &view, NULL));
    EXPECT_EQ(memcmp(view.data, "xxabc", 5), 0);
}

UTEST_F(vmnl_net_buffer_chunked_make_contiguous, keeps_writing_after_last_chunk_emptied)
{
    VmnlNetBufferView view = {.data = NULL, .size = 0};

    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE));
    ASSERT_TRUE(append(utest_fixture->buffer, "abc"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 2, NULL));
    ASSERT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, 5, &view, NULL));
    EXPECT_TRUE(append(utest_fixture->buffer, "de"));
    EXPECT_TRUE(data_equals(utest_fixture->buffer, "xxabcde"));
}

UTEST_F(vmnl_net_buffer_chunked_make_contiguous, moves_first_bytes_of_each_next_chunk)
{
    VmnlNetBufferView views[4];
    size_t nviews = 4;

    ASSERT_TRUE(append(utest_fixture->buffer, "12"));
    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 2));
    ASSERT_TRUE(append(utest_fixture->buffer, "ab"));
    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 4));
    ASSERT_TRUE(append(utest_fixture->buffer, "cd"));
    ASSERT_TRUE(append(utest_fixture->buffer, "ef"));
    ASSERT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 2, NULL));
    EXPECT_TRUE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE, &views[0], NULL));
    EXPECT_EQ(views[0].size, (VmnlNetBufferViewSize) VMNL_NET_BUFFER_CHUNK_SIZE);
    EXPECT_EQ(memcmp(views[0].data + VMNL_NET_BUFFER_CHUNK_SIZE - 2, "ab", 2), 0);
    EXPECT_EQ(vmnl_net_buffer_data(utest_fixture->buffer, 0, views, &nviews), 2 * VMNL_NET_BUFFER_CHUNK_SIZE);
    EXPECT_EQ(nviews, (size_t) 2);
    EXPECT_EQ(views[0].size, (VmnlNetBufferViewSize) VMNL_NET_BUFFER_CHUNK_SIZE);
    EXPECT_EQ(memcmp(views[1].data + views[1].size - 4, "cdef", 4), 0);
}

UTEST_F(vmnl_net_buffer_chunked_make_contiguous, fails_with_more_than_chunk)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBufferView view = {.data = NULL, .size = 42};

    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE + 1));
    EXPECT_FALSE(vmnl_net_buffer_make_contiguous(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE + 1, &view, &error));
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    EXPECT_EQ(view.data, NULL);
    EXPECT_EQ(view.size, (VmnlNetBufferViewSize) 42);
}
