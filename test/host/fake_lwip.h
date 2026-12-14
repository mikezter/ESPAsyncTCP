// Test-side control of the fake lwIP (fake_lwip.cpp).
#pragma once
extern "C" {
#include "lwip/tcp.h"
#include "lwip/dns.h"
}
namespace fake {
extern int live_pcbs;          // pcbs allocated by tcp_new and not yet freed
extern err_t connect_result;   // what tcp_connect returns (ERR_OK = send SYN)
extern bool close_fails;       // tcp_close returns ERR_MEM without freeing (forces the tcp_abort fallback)
// Simulated network events, delivered only to pcbs lwIP still owns (like real lwIP):
void synack_all();   // tcp_input, SYN_SENT + SYN|ACK: state ESTABLISHED, connected(arg, pcb, ERR_OK)
void timeout_all();  // tcp_slowtmr, retransmissions exhausted: unlink, free, then errf(arg, ERR_ABRT)
void rst_all();      // tcp_input, RST: errf(arg, ERR_RST), then unlink and free
void poll_all();    // tcp_slowtmr poll interval: poll(arg, pcb) on every pcb with a poll callback
int active();        // pcbs in the active list
}
