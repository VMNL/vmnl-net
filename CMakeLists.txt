cmake_minimum_required(VERSION 3.28)

project(vmnl_net
  VERSION 0.3.0
  DESCRIPTION "Networking library in C"
  HOMEPAGE_URL "https://github.com/VMNL/vmnl-net"
  LANGUAGES C
)

include(GenerateExportHeader)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(BUILD_SHARED_LIBS "Build a shared library instead of a static one" OFF)
option(VMNL_NET_BUILD_DOCS "Generate the documentation with Doxygen" OFF)
option(VMNL_NET_BUILD_DOCS_INTERNAL "Add the internal headers to the documentation, with VMNL_NET_BUILD_DOCS" OFF)
option(VMNL_NET_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(VMNL_NET_BUILD_BENCHMARKS "Build the benchmarks" OFF)
option(VMNL_NET_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(VMNL_NET_INSTALL "Generate the install rules" ${PROJECT_IS_TOP_LEVEL})
option(VMNL_NET_WARNINGS_AS_ERRORS "Treat the warnings of the library, the tests, the benchmarks and the examples as errors" OFF)
option(VMNL_NET_CLANG_TIDY "Check the library with clang-tidy while building it" OFF)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)

    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    endif()
endif()

add_library(vmnl_net)
add_library(vmnl::net ALIAS vmnl_net)

add_library(vmnl_net_options INTERFACE)
add_library(vmnl_net_warnings INTERFACE)

generate_export_header(vmnl_net
    EXPORT_MACRO_NAME VMNL_NET_API
    EXPORT_FILE_NAME include/vmnl/net_api.h
)

target_sources(vmnl_net
    PRIVATE
        src/version/version.c
        src/version/version_string.c
        src/error/error_as_string.c
        src/error/error_set.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            src/error/posix/error_from_system.c
            src/error/posix/error_from_last_system.c
        >
        $<$<PLATFORM_ID:Windows>:
            src/error/win32/error_from_system.c
            src/error/win32/error_from_last_system.c
        >
        src/allocator/allocator_set.c
        src/list/list_init.c
        src/list/list_size.c
        src/list/list_insert_after.c
        src/list/list_insert_before.c
        src/list/list_remove.c
        src/list/list_splice.c
        src/list/list_rotate_left.c
        src/context/context_create.c
        src/context/context_remaining.c
        src/context/context_advance.c
        src/context/context_destroy.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:src/clock/posix/clock_now.c>
        $<$<PLATFORM_ID:Windows>:src/clock/win32/clock_now.c>
        src/clock/clock_elapsed.c
        src/timer/timer_create.c
        src/timer/timer_is_active.c
        src/timer/timer_interval.c
        src/timer/timer_remaining.c
        src/timer/timer_set_callback.c
        src/timer/timer_set_interval.c
        src/timer/timer_start.c
        src/timer/timer_stop.c
        src/timer/timer_destroy.c
        src/timer/timer_insert.c
        src/buffer/buffer_create.c
        src/buffer/buffer_size.c
        src/buffer/buffer_capacity.c
        src/buffer/buffer_is_empty.c
        src/buffer/buffer_clear.c
        src/buffer/buffer_resize.c
        src/buffer/buffer_shrink.c
        src/buffer/buffer_prepare.c
        src/buffer/buffer_commit.c
        src/buffer/buffer_data.c
        src/buffer/buffer_find.c
        src/buffer/buffer_make_contiguous.c
        src/buffer/buffer_consume.c
        src/buffer/buffer_destroy.c
        src/buffer/contiguous/buffer_contiguous_create.c
        src/buffer/contiguous/buffer_contiguous_clear.c
        src/buffer/contiguous/buffer_contiguous_destroy.c
        src/buffer/flat/buffer_flat_create.c
        src/buffer/buffer_describe.c
        src/buffer/flat/buffer_flat_prepare.c
        src/buffer/flat/buffer_flat_commit.c
        src/buffer/flat/buffer_flat_data.c
        src/buffer/flat/buffer_flat_consume.c
        src/buffer/buffer_describe_pair.c
        src/buffer/buffer_count_views.c
        src/buffer/buffer_count_views_pair.c
        src/buffer/ring/buffer_ring_spans.c
        src/buffer/ring/buffer_ring_resize.c
        src/buffer/ring/buffer_ring_shrink.c
        src/buffer/ring/buffer_ring_prepare.c
        src/buffer/ring/buffer_ring_commit.c
        src/buffer/ring/buffer_ring_data.c
        src/buffer/ring/buffer_ring_make_contiguous.c
        src/buffer/ring/buffer_ring_consume.c
        src/buffer/dynamic/buffer_dynamic_resize.c
        src/buffer/dynamic/buffer_dynamic_shrink.c
        src/buffer/dynamic/buffer_dynamic_prepare.c
        src/buffer/chunked/buffer_chunked_create.c
        src/buffer/chunked/buffer_chunked_writing_chunk.c
        src/buffer/chunked/buffer_chunked_clear.c
        src/buffer/chunked/buffer_chunked_resize.c
        src/buffer/chunked/buffer_chunked_shrink.c
        src/buffer/chunked/buffer_chunked_prepare.c
        src/buffer/chunked/buffer_chunked_commit.c
        src/buffer/chunked/buffer_chunked_data.c
        src/buffer/chunked/buffer_chunked_make_contiguous.c
        src/buffer/chunked/buffer_chunked_consume.c
        src/buffer/chunked/buffer_chunked_destroy_chunks.c
        src/buffer/chunked/buffer_chunked_destroy.c
        src/address/address_make.c
        src/address/address_version.c
        src/address/address_as_string.c
        src/address/address_is_equal.c
        src/address/address_as_sockaddr.c
        src/address/address_from_sockaddr.c
        src/socket/socket_prepare.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            src/socket/system/posix/socket_system_open.c
        >
        $<$<PLATFORM_ID:Windows>:
            src/socket/system/win32/socket_system_open.c
        >
        src/socket/system/socket_system_local_address.c
        src/socket/system/socket_system_peer_address.c
        src/socket/system/socket_system_await_connection.c
        src/socket/system/socket_system_set_option.c
        $<$<PLATFORM_ID:Darwin>:
            src/socket/system/posix/socket_system_non_blocking.c
            src/socket/system/posix/socket_system_no_inheritance.c
        >
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            src/socket/system/posix/socket_system_reuse_address.c
        >
        $<$<PLATFORM_ID:Windows>:
            src/socket/system/win32/socket_system_non_blocking.c
            src/socket/system/win32/socket_system_no_inheritance.c
            src/socket/system/win32/socket_system_reuse_address.c
        >
        src/socket/system/socket_system_set_receive_buffer_size.c
        src/socket/system/socket_system_set_send_buffer_size.c
        src/socket/system/socket_system_bind.c
        src/socket/system/socket_system_listen.c
        src/socket/system/socket_system_accept.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            src/socket/system/posix/socket_system_connect.c
        >
        $<$<PLATFORM_ID:Windows>:
            src/socket/system/win32/socket_system_connect.c
        >
        src/socket/system/socket_system_wait_for.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            src/socket/system/posix/socket_system_send_to.c
            src/socket/system/posix/socket_system_receive_from.c
        >
        $<$<PLATFORM_ID:Windows>:
            src/socket/system/win32/socket_system_send_to.c
            src/socket/system/win32/socket_system_receive_from.c
        >
        src/socket/system/socket_system_shutdown.c
        src/socket/system/socket_system_abort.c
        $<$<NOT:$<PLATFORM_ID:Windows>>:
            src/socket/system/posix/socket_system_close.c
        >
        $<$<PLATFORM_ID:Windows>:
            src/socket/system/win32/socket_system_close.c
        >
        src/socket/datagram/socket_datagram_create.c
        src/socket/datagram/socket_datagram_handle.c
        src/socket/datagram/socket_datagram_local_address.c
        src/socket/datagram/socket_datagram_peer_address.c
        src/socket/datagram/socket_datagram_set_broadcast.c
        src/socket/datagram/socket_datagram_set_receive_buffer_size.c
        src/socket/datagram/socket_datagram_set_send_buffer_size.c
        src/socket/datagram/socket_datagram_set_receive_limit.c
        src/socket/datagram/socket_datagram_bind.c
        src/socket/datagram/socket_datagram_connect.c
        src/socket/datagram/socket_datagram_wait_for.c
        src/socket/datagram/socket_datagram_send.c
        src/socket/datagram/socket_datagram_send_views.c
        src/socket/datagram/socket_datagram_send_to.c
        src/socket/datagram/socket_datagram_send_to_views.c
        src/socket/datagram/socket_datagram_receive.c
        src/socket/datagram/socket_datagram_receive_views.c
        src/socket/datagram/socket_datagram_receive_from.c
        src/socket/datagram/socket_datagram_receive_from_views.c
        src/socket/datagram/socket_datagram_destroy.c
        src/socket/datagram/udp/socket_datagram_udp_create.c
        src/socket/datagram/udp/socket_datagram_udp_destroy.c
        src/socket/stream/socket_stream_create.c
        src/socket/stream/socket_stream_handle.c
        src/socket/stream/socket_stream_local_address.c
        src/socket/stream/socket_stream_peer_address.c
        src/socket/stream/socket_stream_set_no_delay.c
        src/socket/stream/socket_stream_set_keep_alive.c
        src/socket/stream/socket_stream_set_receive_buffer_size.c
        src/socket/stream/socket_stream_set_send_buffer_size.c
        src/socket/stream/socket_stream_set_receive_limit.c
        src/socket/stream/socket_stream_connect.c
        src/socket/stream/socket_stream_wait_for.c
        src/socket/stream/socket_stream_send.c
        src/socket/stream/socket_stream_send_views.c
        src/socket/stream/socket_stream_receive.c
        src/socket/stream/socket_stream_receive_views.c
        src/socket/stream/socket_stream_shutdown.c
        src/socket/stream/socket_stream_abort.c
        src/socket/stream/socket_stream_destroy.c
        src/socket/stream/tcp/socket_stream_tcp_create.c
        src/socket/stream/tcp/socket_stream_tcp_accept.c
        src/socket/stream/tcp/socket_stream_tcp_wait_for.c
        src/socket/stream/tcp/socket_stream_tcp_abort.c
        src/socket/stream/tcp/socket_stream_tcp_destroy.c
        src/socket/listener/socket_listener_create.c
        src/socket/listener/socket_listener_handle.c
        src/socket/listener/socket_listener_local_address.c
        src/socket/listener/socket_listener_listen.c
        src/socket/listener/socket_listener_accept.c
        src/socket/listener/socket_listener_wait_for.c
        src/socket/listener/socket_listener_destroy.c
        src/socket/listener/tcp/socket_listener_tcp_create.c
        src/socket/listener/tcp/socket_listener_tcp_destroy.c
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include ${PROJECT_BINARY_DIR}/include
        FILES
            ${PROJECT_BINARY_DIR}/include/vmnl/net_api.h
            include/vmnl/net/attribute.h
            include/vmnl/net/version.h
            include/vmnl/net/error.h
            include/vmnl/net/allocator.h
            include/vmnl/net/context.h
            include/vmnl/net/clock.h
            include/vmnl/net/timer.h
            include/vmnl/net/buffer.h
            include/vmnl/net/address.h
            include/vmnl/net/handle.h
            include/vmnl/net/socket.h
            include/vmnl/net/socket/datagram.h
            include/vmnl/net/socket/stream.h
            include/vmnl/net/socket/listener.h
)

set_target_properties(vmnl_net_options PROPERTIES INTERFACE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(vmnl_net_warnings
      INTERFACE
        /W4
        $<$<BOOL:${VMNL_NET_WARNINGS_AS_ERRORS}>:/WX>
    )
else()
    target_compile_options(vmnl_net_warnings
      INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wcast-align -Wpointer-arith -Wvla -Wformat=2
        $<$<COMPILE_LANGUAGE:C>:-Wstrict-prototypes -Wmissing-prototypes>
        $<$<BOOL:${VMNL_NET_WARNINGS_AS_ERRORS}>:-Werror>
    )
endif()

target_include_directories(vmnl_net PRIVATE src)

target_compile_features(vmnl_net PUBLIC c_std_11)

target_compile_definitions(vmnl_net
  PRIVATE
    VMNL_NET_VERSION="${PROJECT_VERSION}"
    VMNL_NET_PROJECT_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    VMNL_NET_PROJECT_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    VMNL_NET_PROJECT_VERSION_PATCH=${PROJECT_VERSION_PATCH}
    $<$<NOT:$<PLATFORM_ID:Windows>>:_POSIX_C_SOURCE=200809L> # POSIX.1-2008
    $<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN>
    $<$<PLATFORM_ID:Windows>:_WIN32_WINNT=0x0A00> # Windows 10
)

target_link_libraries(vmnl_net
  PRIVATE
    $<BUILD_INTERFACE:vmnl_net_options>
    $<BUILD_INTERFACE:vmnl_net_warnings>
    $<$<PLATFORM_ID:Windows>:ws2_32>
)

set_target_properties(vmnl_net
  PROPERTIES
    C_VISIBILITY_PRESET hidden
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

if(PROJECT_IS_TOP_LEVEL)
    include(${PROJECT_SOURCE_DIR}/cmake/compile_commands.cmake)
    include(${PROJECT_SOURCE_DIR}/cmake/format.cmake)
endif()

if(VMNL_NET_CLANG_TIDY)
    include(${PROJECT_SOURCE_DIR}/cmake/tidy.cmake)
endif()

if(VMNL_NET_BUILD_DOCS)
    include(${PROJECT_SOURCE_DIR}/cmake/doxygen.cmake)
endif()

if(VMNL_NET_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    include(${PROJECT_SOURCE_DIR}/cmake/coverage.cmake)
    include(${PROJECT_SOURCE_DIR}/cmake/mutation.cmake)
endif()

if(VMNL_NET_BUILD_BENCHMARKS)
    add_subdirectory(bench)
endif()

if(VMNL_NET_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(VMNL_NET_INSTALL)
    include(${PROJECT_SOURCE_DIR}/cmake/install.cmake)
endif()
