#include "buffer_tests.h"

BUFFER_FIXTURE_I(vmnl_net_buffer_find, types, 16)

UTEST_I(vmnl_net_buffer_find, finds_sequence, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello world"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "world", 0, 5, &position));
    EXPECT_EQ(position, (size_t) 6);
}

UTEST_I(vmnl_net_buffer_find, finds_first_match, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "abab"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "ab", 0, 2, &position));
    EXPECT_EQ(position, (size_t) 0);
}

UTEST_I(vmnl_net_buffer_find, finds_match_after_partial_match, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "aab"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "ab", 0, 2, &position));
    EXPECT_EQ(position, (size_t) 1);
}

UTEST_I(vmnl_net_buffer_find, finds_match_after_offset, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "abab"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "ab", 1, 2, &position));
    EXPECT_EQ(position, (size_t) 2);
}

UTEST_I(vmnl_net_buffer_find, finds_match_at_offset, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "abab"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "ab", 2, 2, &position));
    EXPECT_EQ(position, (size_t) 2);
}

UTEST_I(vmnl_net_buffer_find, finds_match_ending_at_last_byte, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "lo", 0, 2, &position));
    EXPECT_EQ(position, (size_t) 3);
}

UTEST_I(vmnl_net_buffer_find, finds_empty_sequence_at_offset, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "", 2, 0, &position));
    EXPECT_EQ(position, (size_t) 2);
}

UTEST_I(vmnl_net_buffer_find, finds_empty_sequence_with_offset_at_size, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_find(utest_fixture->buffer, "", 5, 0, &position));
    EXPECT_EQ(position, (size_t) 5);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_with_empty_sequence_and_offset_past_size, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "", 6, 0, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_without_match, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "xyz", 0, 3, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_when_match_starts_before_offset, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "ll", 3, 2, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_when_match_passes_last_byte, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "lol", 0, 3, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_with_sequence_longer_than_bytes_after_offset, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "llo", 3, 3, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_with_sequence_longer_than_stored_bytes, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "hello!", 1, 6, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_with_offset_past_size, NTYPES)
{
    size_t position = 42;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "o", 6, 1, &position));
    EXPECT_EQ(position, (size_t) 42);
}

UTEST_I(vmnl_net_buffer_find, keeps_position_when_empty, NTYPES)
{
    size_t position = 42;

    EXPECT_FALSE(vmnl_net_buffer_find(utest_fixture->buffer, "a", 0, 1, &position));
    EXPECT_EQ(position, (size_t) 42);
}
