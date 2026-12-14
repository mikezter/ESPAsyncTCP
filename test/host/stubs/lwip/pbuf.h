#pragma once
#include "lwip/opt.h"
#define PBUF_FLAG_PUSH 0x01U
struct pbuf { struct pbuf *next; void *payload; u16_t tot_len; u16_t len; u8_t flags; };
u8_t pbuf_free(struct pbuf *p);
void pbuf_chain(struct pbuf *head, struct pbuf *tail);
