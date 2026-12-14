// Minimal IPAddress stub (IPv4 only), conversions as in the ESP8266 core.
#pragma once
#include <stdint.h>
extern "C" {
#include "lwip/ip_addr.h"
}
class IPAddress {
  ip_addr_t _ip;
 public:
  IPAddress() { _ip.addr = 0; }
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { _ip.addr = a | (b << 8) | (c << 16) | ((uint32_t)d << 24); }
  IPAddress(uint32_t a) { _ip.addr = a; }
  IPAddress(int a) { _ip.addr = (uint32_t)a; }
  IPAddress(const ip_addr_t &a) { _ip = a; }
  IPAddress(const ip_addr_t *a) { _ip = *a; }
  operator uint32_t() const { return _ip.addr; }
  operator ip_addr_t *() { return &_ip; }
  operator const ip_addr_t *() const { return &_ip; }
  bool operator==(const IPAddress &o) const { return _ip.addr == o._ip.addr; }
};
#define IP_ANY_TYPE IPAddress(0)
