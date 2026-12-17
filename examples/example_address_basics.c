#include <vmnl/net/address.h>
#include <vmnl/net/error.h>

#include <stdio.h>

int main(void)
{
    //! [make]
    VmnlNetError error;
    VmnlNetAddress address;

    // Only the text of an IP is parsed, so a host name like localhost fails.
    if (vmnl_net_address_make("192.0.2.1", 8080, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }
    //! [make]

    //! [as_string]
    // VMNL_NET_ADDRESS_AS_STRING_SIZE fits the text of any IP address, null byte included.
    char ip_address[VMNL_NET_ADDRESS_AS_STRING_SIZE];

    // The text holds the IP only, so we print the port ourselves.
    vmnl_net_address_as_string(&address, ip_address, sizeof ip_address, NULL);
    printf("%s:%u\n", ip_address, (unsigned) address.port); // 192.0.2.1:8080
    //! [as_string]

    //! [is_equal]
    VmnlNetAddress mapped;

    // The same IPv4 address, written mapped into IPv6.
    if (vmnl_net_address_make("::ffff:192.0.2.1", 8080, &mapped, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }

    // We never compare with memcmp(), as the struct has padding bytes.
    printf("%d\n", vmnl_net_address_is_equal(&address, &mapped)); // 1
    //! [is_equal]

    return 0;
}
