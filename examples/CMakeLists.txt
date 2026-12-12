set(VMNL_NET_BLOCKING_EXAMPLES socket_stream_echo)

foreach(example version_string error_as_string allocator_set context_create clock_elapsed timer_start buffer_basics address_basics socket_datagram_basics socket_stream_basics socket_stream_echo)
    add_executable(vmnl_net_example_${example} example_${example}.c)
    target_link_libraries(vmnl_net_example_${example}
      PRIVATE
        vmnl::net
        vmnl_net_warnings
    )
    if(NOT example IN_LIST VMNL_NET_BLOCKING_EXAMPLES)
        add_test(NAME vmnl_net_example_${example} COMMAND vmnl_net_example_${example})
    endif()
endforeach()
