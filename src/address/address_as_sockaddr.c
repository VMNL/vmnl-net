#include "address/address_internal.h"

bool vmnl_net_address_as_sockaddr(const VmnlNetAddress *address, int family, struct sockaddr_storage *storage, socklen_t *socklen)
{
    struct sockaddr_in6 ipv6;
    struct sockaddr_in ipv4;

    switch (family) {
        case AF_INET6: {
            ipv6 = (struct sockaddr_in6) {.sin6_family = AF_INET6, .sin6_port = htons(address->port), .sin6_scope_id = address->scope};
            memcpy(&ipv6.sin6_addr, address->ip, sizeof address->ip);
            memcpy(storage, &ipv6, sizeof ipv6);
            *socklen = sizeof ipv6;
            return true;
        }
        case AF_INET: {
            if (vmnl_net_address_version(address) == VMNL_NET_ADDRESS_IPV6) {
                return false;
            }
            ipv4 = (struct sockaddr_in) {.sin_family = AF_INET, .sin_port = htons(address->port)};
            memcpy(&ipv4.sin_addr, &address->ip[VMNL_NET_ADDRESS_IPV4_OFFSET], sizeof ipv4.sin_addr);
            memcpy(storage, &ipv4, sizeof ipv4);
            *socklen = sizeof ipv4;
            return true;
        }
        default:
            return false;
    }
}
