#include "address/address_internal.h"

bool vmnl_net_address_from_sockaddr(const struct sockaddr_storage *storage, VmnlNetAddress *address)
{
    struct sockaddr_in6 ipv6;
    struct sockaddr_in ipv4;

    switch (storage->ss_family) {
        case AF_INET6: {
            memcpy(&ipv6, storage, sizeof ipv6);
            *address = (VmnlNetAddress) {.port = ntohs(ipv6.sin6_port), .scope = ipv6.sin6_scope_id};
            memcpy(address->ip, &ipv6.sin6_addr, sizeof address->ip);
            return true;
        }
        case AF_INET: {
            memcpy(&ipv4, storage, sizeof ipv4);
            *address = (VmnlNetAddress) {.port = ntohs(ipv4.sin_port)};
            memcpy(address->ip, vmnl_net_address_ipv4_prefix, VMNL_NET_ADDRESS_IPV4_OFFSET);
            memcpy(&address->ip[VMNL_NET_ADDRESS_IPV4_OFFSET], &ipv4.sin_addr, sizeof ipv4.sin_addr);
            return true;
        }
        default:
            return false;
    }
}
