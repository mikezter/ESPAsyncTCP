// Fake lwIP 2.1 raw TCP API (only what ESPAsyncTCP.cpp uses). Implementation: fake_lwip.cpp
#pragma once
#include "lwip/opt.h"
#include "lwip/ip_addr.h"
#include "lwip/pbuf.h"
enum tcp_state { CLOSED = 0, LISTEN = 1, SYN_SENT = 2, SYN_RCVD = 3, ESTABLISHED = 4,
                 FIN_WAIT_1 = 5, FIN_WAIT_2 = 6, CLOSE_WAIT = 7, CLOSING = 8, LAST_ACK = 9, TIME_WAIT = 10 };
struct tcp_pcb;
typedef err_t (*tcp_accept_fn)(void *arg, struct tcp_pcb *newpcb, err_t err);
typedef err_t (*tcp_recv_fn)(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err);
typedef err_t (*tcp_sent_fn)(void *arg, struct tcp_pcb *tpcb, u16_t len);
typedef err_t (*tcp_poll_fn)(void *arg, struct tcp_pcb *tpcb);
typedef void  (*tcp_err_fn)(void *arg, err_t err);
typedef err_t (*tcp_connected_fn)(void *arg, struct tcp_pcb *tpcb, err_t err);
struct tcp_pcb {
  ip_addr_t local_ip, remote_ip;
  enum tcp_state state;
  u8_t prio;
  u16_t local_port, remote_port;
  void *callback_arg;
  tcp_accept_fn accept;
  tcp_recv_fn recv;
  tcp_sent_fn sent;
  tcp_poll_fn poll;
  tcp_err_fn errf;
  tcp_connected_fn connected;
  u8_t pollinterval;
  u8_t flags;
  u16_t mss;
  u16_t snd_buf;
};
#define TCP_PRIO_MIN 1
#define TF_NODELAY 0x40U
#define tcp_nagle_disable(pcb)  ((pcb)->flags |= TF_NODELAY)
#define tcp_nagle_enable(pcb)   ((pcb)->flags = (u8_t)((pcb)->flags & ~TF_NODELAY))
#define tcp_nagle_disabled(pcb) (((pcb)->flags & TF_NODELAY) != 0)
#define tcp_mss(pcb)            ((pcb)->mss)
#define tcp_sndbuf(pcb)         ((pcb)->snd_buf)
#define tcp_listen(pcb) tcp_listen_with_backlog(pcb, 255)

struct tcp_pcb *tcp_new(void);
struct tcp_pcb *tcp_new_ip_type(u8_t type);
void  tcp_arg(struct tcp_pcb *pcb, void *arg);
void  tcp_recv(struct tcp_pcb *pcb, tcp_recv_fn recv);
void  tcp_sent(struct tcp_pcb *pcb, tcp_sent_fn sent);
void  tcp_err(struct tcp_pcb *pcb, tcp_err_fn err);
void  tcp_accept(struct tcp_pcb *pcb, tcp_accept_fn accept);
void  tcp_poll(struct tcp_pcb *pcb, tcp_poll_fn poll, u8_t interval);
void  tcp_setprio(struct tcp_pcb *pcb, u8_t prio);
void  tcp_recved(struct tcp_pcb *pcb, u16_t len);
err_t tcp_bind(struct tcp_pcb *pcb, const ip_addr_t *ipaddr, u16_t port);
err_t tcp_connect(struct tcp_pcb *pcb, const ip_addr_t *ipaddr, u16_t port, tcp_connected_fn connected);
struct tcp_pcb *tcp_listen_with_backlog(struct tcp_pcb *pcb, u8_t backlog);
void  tcp_abort(struct tcp_pcb *pcb);
err_t tcp_close(struct tcp_pcb *pcb);
err_t tcp_write(struct tcp_pcb *pcb, const void *dataptr, u16_t len, u8_t apiflags);
err_t tcp_output(struct tcp_pcb *pcb);
