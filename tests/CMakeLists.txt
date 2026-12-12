include(FetchContent)
include(${PROJECT_SOURCE_DIR}/cmake/utest.cmake)

FetchContent_Declare(utest
  URL https://github.com/sheredom/utest.h/archive/df92c7589f7f1d1bd22489cc029e8a61ef538588.tar.gz
  URL_HASH SHA256=00e8918b42a8e10efaeb38ca7d6a9c32cea14b956e8d511a8379cd26288718b5
)

FetchContent_MakeAvailable(utest)

add_executable(vmnl_net_tests)

target_sources(vmnl_net_tests
  PRIVATE
    main.c
    api/version/version_tests.c
    api/version/version_string_tests.c
    api/error/error_as_string_tests.c
    api/allocator/allocator_set_tests.c
    api/context/context_create_tests.c
    api/context/context_remaining_tests.c
    api/context/context_advance_tests.c
    api/context/context_destroy_tests.c
    api/clock/clock_now_tests.c
    api/clock/clock_elapsed_tests.c
    api/timer/timer_create_tests.c
    api/timer/timer_is_active_tests.c
    api/timer/timer_interval_tests.c
    api/timer/timer_remaining_tests.c
    api/timer/timer_set_callback_tests.c
    api/timer/timer_set_interval_tests.c
    api/timer/timer_start_tests.c
    api/timer/timer_stop_tests.c
    api/timer/timer_destroy_tests.c
    api/buffer/buffer_create_tests.c
    api/buffer/buffer_size_tests.c
    api/buffer/buffer_capacity_tests.c
    api/buffer/buffer_is_empty_tests.c
    api/buffer/buffer_clear_tests.c
    api/buffer/buffer_resize_tests.c
    api/buffer/buffer_shrink_tests.c
    api/buffer/buffer_prepare_tests.c
    api/buffer/buffer_commit_tests.c
    api/buffer/buffer_data_tests.c
    api/buffer/buffer_consume_tests.c
    api/buffer/buffer_destroy_tests.c
    api/buffer/flat/buffer_flat_create_tests.c
    api/buffer/flat/buffer_flat_resize_tests.c
    api/buffer/flat/buffer_flat_shrink_tests.c
    api/buffer/flat/buffer_flat_prepare_tests.c
    api/buffer/flat/buffer_flat_commit_tests.c
    api/buffer/ring/buffer_ring_create_tests.c
    api/buffer/ring/buffer_ring_resize_tests.c
    api/buffer/ring/buffer_ring_shrink_tests.c
    api/buffer/ring/buffer_ring_prepare_tests.c
    api/buffer/ring/buffer_ring_commit_tests.c
    api/buffer/ring/buffer_ring_data_tests.c
    api/buffer/ring/buffer_ring_consume_tests.c
    api/buffer/dynamic/buffer_dynamic_create_tests.c
    api/buffer/dynamic/buffer_dynamic_resize_tests.c
    api/buffer/dynamic/buffer_dynamic_shrink_tests.c
    api/buffer/dynamic/buffer_dynamic_prepare_tests.c
    api/buffer/chunked/buffer_chunked_create_tests.c
    api/buffer/chunked/buffer_chunked_resize_tests.c
    api/buffer/chunked/buffer_chunked_shrink_tests.c
    api/buffer/chunked/buffer_chunked_prepare_tests.c
    api/buffer/chunked/buffer_chunked_commit_tests.c
    api/buffer/chunked/buffer_chunked_data_tests.c
    api/buffer/chunked/buffer_chunked_consume_tests.c
    api/address/address_make_tests.c
    api/address/address_version_tests.c
    api/address/address_as_string_tests.c
    api/address/address_is_equal_tests.c
    api/socket/datagram/socket_datagram_create_tests.c
    $<$<NOT:$<PLATFORM_ID:Windows>>:api/socket/datagram/posix/socket_datagram_create_tests.c>
    api/socket/datagram/socket_datagram_handle_tests.c
    api/socket/datagram/socket_datagram_local_address_tests.c
    api/socket/datagram/socket_datagram_peer_address_tests.c
    api/socket/datagram/socket_datagram_set_broadcast_tests.c
    api/socket/datagram/socket_datagram_set_receive_buffer_size_tests.c
    api/socket/datagram/socket_datagram_set_send_buffer_size_tests.c
    api/socket/datagram/socket_datagram_set_receive_limit_tests.c
    api/socket/datagram/socket_datagram_bind_tests.c
    api/socket/datagram/socket_datagram_connect_tests.c
    api/socket/datagram/socket_datagram_wait_for_tests.c
    $<$<NOT:$<PLATFORM_ID:Windows>>:api/socket/datagram/posix/socket_datagram_wait_for_tests.c>
    api/socket/datagram/socket_datagram_send_tests.c
    api/socket/datagram/socket_datagram_send_views_tests.c
    api/socket/datagram/socket_datagram_send_to_tests.c
    api/socket/datagram/socket_datagram_send_to_views_tests.c
    api/socket/datagram/socket_datagram_receive_tests.c
    api/socket/datagram/socket_datagram_receive_views_tests.c
    api/socket/datagram/socket_datagram_receive_from_tests.c
    api/socket/datagram/socket_datagram_receive_from_views_tests.c
    api/socket/datagram/socket_datagram_destroy_tests.c
)

if(NOT BUILD_SHARED_LIBS)
    target_sources(vmnl_net_tests
      PRIVATE
        internal/list/list_entry_tests.c
        internal/list/list_front_tests.c
        internal/list/list_back_tests.c
        internal/list/list_foreach_tests.c
        internal/list/list_foreach_reverse_tests.c
        internal/list/list_foreach_from_tests.c
        internal/list/list_foreach_reverse_from_tests.c
        internal/list/list_init_tests.c
        internal/list/list_is_empty_tests.c
        internal/list/list_size_tests.c
        internal/list/list_insert_after_tests.c
        internal/list/list_insert_before_tests.c
        internal/list/list_push_front_tests.c
        internal/list/list_push_back_tests.c
        internal/list/list_remove_tests.c
        internal/list/list_splice_tests.c
        internal/list/list_rotate_left_tests.c
        internal/buffer/buffer_describe_tests.c
        internal/buffer/buffer_describe_pair_tests.c
        internal/buffer/buffer_count_views_tests.c
        internal/buffer/buffer_count_views_pair_tests.c
        internal/address/address_as_sockaddr_tests.c
        internal/address/address_from_sockaddr_tests.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            internal/error/posix/error_from_system_tests.c
            internal/error/posix/error_from_last_system_tests.c
        >
        $<$<PLATFORM_ID:Windows>:
            internal/error/win32/error_from_system_tests.c
            internal/error/win32/error_from_last_system_tests.c
        >
    )
endif()


target_include_directories(vmnl_net_tests SYSTEM PRIVATE ${utest_SOURCE_DIR})
target_include_directories(vmnl_net_tests PRIVATE ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/tests)

target_link_libraries(vmnl_net_tests
  PRIVATE
    vmnl::net
    vmnl_net_warnings
    $<$<PLATFORM_ID:Windows>:ws2_32>
)

utest_discover_tests(vmnl_net_tests)
