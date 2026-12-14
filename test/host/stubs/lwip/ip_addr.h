#pragma once
#include <stdint.h>
struct ip_addr { uint32_t addr; };
typedef struct ip_addr ip_addr_t;
#define IPADDR_TYPE_ANY 46
