// Fake lwIP 2.1 raw TCP API, modelled on STABLE-2_1_3_RELEASE src/core/tcp.c / tcp_in.c:
//  - tcp_close() in SYN_SENT (or CLOSED) frees the pcb at once, no callback (tcp_close_shutdown)
//  - tcp_close() in ESTABLISHED sends FIN; the pcb stays in lwIP (here: state FIN_WAIT_1, active list)
//  - tcp_abort() frees the pcb, THEN calls errf(arg, ERR_ABRT) (tcp_abandon)
//  - connect timeout (tcp_slowtmr) frees the pcb, THEN calls errf(arg, ERR_ABRT)
//  - RST in tcp_input calls errf(arg, ERR_RST), THEN frees the pcb
//  - tcp_connect() failure leaves the pcb allocated and owned by the caller
// Every pcb is a separate heap object, so ASan flags any access to a freed one.
#include "fake_lwip.h"
#include <cstdio>
#include <vector>
#include <algorithm>
#include <ctime>

extern "C" unsigned long millis(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1000UL + ts.tv_nsec / 1000000UL;
}

namespace fake {
int live_pcbs = 0;
err_t connect_result = ERR_OK;
bool close_fails = false;
static std::vector<tcp_pcb*> active_list;  // like tcp_active_pcbs
static void unlink(tcp_pcb *p) { active_list.erase(std::remove(active_list.begin(), active_list.end(), p), active_list.end()); }
static void pcb_free(tcp_pcb *p) { delete p; --live_pcbs; }
int active() { return (int)active_list.size(); }

void synack_all() {
  std::vector<tcp_pcb*> l = active_list;
  for (tcp_pcb *p : l) {
    if (p->state != SYN_SENT) continue;
    p->state = ESTABLISHED;
    if (p->connected) p->connected(p->callback_arg, p, ERR_OK);  // TCP_EVENT_CONNECTED
  }
}
void timeout_all() {
  std::vector<tcp_pcb*> l = active_list;
  for (tcp_pcb *p : l) {
    unlink(p);
    tcp_err_fn errf = p->errf; void *arg = p->callback_arg;
    pcb_free(p);
    if (errf) errf(arg, ERR_ABRT);                                // TCP_EVENT_ERR after tcp_free
  }
}
void rst_all() {
  std::vector<tcp_pcb*> l = active_list;
  for (tcp_pcb *p : l) {
    if (p->errf) p->errf(p->callback_arg, ERR_RST);               // TCP_EVENT_ERR before tcp_free
    unlink(p);
    pcb_free(p);
  }
}
void poll_all() {
  std::vector<tcp_pcb*> l = active_list;
  for (tcp_pcb *p : l)
    if (p->poll) p->poll(p->callback_arg, p);
}
}  // namespace fake

using namespace fake;
extern "C" {
tcp_pcb *tcp_new(void) { tcp_pcb *p = new tcp_pcb(); p->state = CLOSED; p->mss = 536; p->snd_buf = 2920; ++live_pcbs; return p; }
tcp_pcb *tcp_new_ip_type(u8_t) { return tcp_new(); }
void tcp_arg(tcp_pcb *p, void *arg) { p->callback_arg = arg; }
void tcp_recv(tcp_pcb *p, tcp_recv_fn f) { p->recv = f; }
void tcp_sent(tcp_pcb *p, tcp_sent_fn f) { p->sent = f; }
void tcp_err(tcp_pcb *p, tcp_err_fn f) { p->errf = f; }
void tcp_accept(tcp_pcb *p, tcp_accept_fn f) { p->accept = f; }
void tcp_poll(tcp_pcb *p, tcp_poll_fn f, u8_t i) { p->poll = f; p->pollinterval = i; }
void tcp_setprio(tcp_pcb *p, u8_t prio) { p->prio = prio; }
void tcp_recved(tcp_pcb *p, u16_t) { (void)p->state; }
err_t tcp_bind(tcp_pcb *p, const ip_addr_t *a, u16_t port) { p->local_ip = *a; p->local_port = port; return ERR_OK; }
err_t tcp_connect(tcp_pcb *p, const ip_addr_t *a, u16_t port, tcp_connected_fn cb) {
  if (p->state != CLOSED) return ERR_ISCONN;
  if (connect_result != ERR_OK) return connect_result;            // pcb NOT freed, caller owns it
  p->remote_ip = *a; p->remote_port = port; p->connected = cb; p->state = SYN_SENT;
  active_list.push_back(p);
  return ERR_OK;
}
tcp_pcb *tcp_listen_with_backlog(tcp_pcb *p, u8_t) { p->state = LISTEN; return p; }
void tcp_abort(tcp_pcb *p) {                                         // tcp_abandon(pcb, 1)
  tcp_err_fn errf = p->errf; void *arg = p->callback_arg;
  unlink(p);
  pcb_free(p);
  if (errf) errf(arg, ERR_ABRT);
}
err_t tcp_close(tcp_pcb *p) {
  enum tcp_state s = p->state;                                       // ASan: use of a freed pcb shows here
  if (close_fails) return ERR_MEM;
  switch (s) {
    case CLOSED: case LISTEN: case SYN_SENT:
      unlink(p); pcb_free(p); return ERR_OK;                         // freed, no callback
    default:
      p->state = FIN_WAIT_1; return ERR_OK;                          // lwIP keeps it; timeout_all() reaps it
  }
}
err_t tcp_write(tcp_pcb *p, const void *, u16_t, u8_t) { (void)p->state; return ERR_OK; }
err_t tcp_output(tcp_pcb *p) { (void)p->state; return ERR_OK; }
u8_t pbuf_free(struct pbuf *) { return 1; }
err_t dns_gethostbyname(const char *, ip_addr_t *addr, dns_found_callback, void *) { addr->addr = 0x0100000a; return ERR_OK; }
}
