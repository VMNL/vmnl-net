#include "../buffer_tests.h"

BUFFER_FIXTURE_F(vmnl_net_buffer_chunked_find, VMNL_NET_BUFFER_CHUNKED, 0)

UTEST_F(vmnl_net_buffer_chunked_find, finds_sequence_across_chunks)
{
    size_t position = 42;

    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE - 1));
    ASSERT_TRUE(append(utest_fixture->buffer, "abc"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "abc", 0, 3, &position));
    EXPECT_EQ(position, VMNL_NET_BUFFER_CHUNK_SIZE - 1);
}

UTEST_F(vmnl_net_buffer_chunked_find, finds_sequence_in_later_chunk)
{
    size_t position = 42;

    ASSERT_TRUE(commit(utest_fixture->buffer, VMNL_NET_BUFFER_CHUNK_SIZE));
    ASSERT_TRUE(append(utest_fixture->buffer, "abc"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "bc", 0, 2, &position));
    EXPECT_EQ(position, VMNL_NET_BUFFER_CHUNK_SIZE + 1);
}
