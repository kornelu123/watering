#include "hal_network.h"
#include "hal_system.h"
#include "sched.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"

#include "proto.h"
#include "dispatcher.h"

#define TCP_PORT 8080

#define MAX_CLIENTS             2
#define NETWORK_TASK_TIMEOUT_MS 100
#define MIN_BACKOFF_MS          500
#define MAX_BACKOFF_MS          30000

typedef enum {
  NET_DISCONNECTED,
  NET_CONNECTING,
  NET_CONNECTED
} net_state_t;

typedef struct {
  struct tcp_pcb *tcp_pcb;
  ip_addr_t remote_addr;
  uint8_t buffer[BUF_LEN];
  uint16_t buffer_len;
  net_state_t state;
  uint64_t next_try_us;
  uint32_t backoff_ms;
  hal_net_conn_t *out_conn_ptr;
} net_client_t;

static net_client_t clients[MAX_CLIENTS];
static uint8_t client_count = 0;

extern task_ctx_t network_task_ctx;

static void
client_disconnected(net_client_t *client)
{
  client->tcp_pcb = NULL;
  client->state = NET_DISCONNECTED;
  client->buffer_len = 0;

  if (client->out_conn_ptr != NULL) {
    *(client->out_conn_ptr) = NULL;
  }

  client->next_try_us = hal_system_get_time_us() + (uint64_t)client->backoff_ms * 1000;
  client->backoff_ms *= 2;
  if (client->backoff_ms > MAX_BACKOFF_MS) {
    client->backoff_ms = MAX_BACKOFF_MS;
  }
  enable_task(&network_task_ctx);
}

static void
client_detach(struct tcp_pcb *tpcb)
{
  tcp_arg(tpcb, NULL);
  tcp_recv(tpcb, NULL);
  tcp_err(tpcb, NULL);
}

static err_t
client_abort(net_client_t *client)
{
  struct tcp_pcb *tpcb = client->tcp_pcb;

  client_detach(tpcb);
  tcp_abort(tpcb);
  client_disconnected(client);

  return ERR_ABRT;
}

static err_t
client_close(net_client_t *client)
{
  struct tcp_pcb *tpcb = client->tcp_pcb;

  client_detach(tpcb);
  if (tcp_close(tpcb) != ERR_OK) {
    tcp_abort(tpcb);
    client_disconnected(client);
    return ERR_ABRT;
  }

  client_disconnected(client);
  return ERR_OK;
}

static void
tcp_client_err(void *arg, err_t err)
{
  net_client_t *client = (net_client_t *)arg;

  if (client != NULL) {
    printf("TCP error %d, reconnecting\n", err);
    client_disconnected(client);
  }
}

static err_t
tcp_client_connected(void *arg, struct tcp_pcb *tpcb, err_t err)
{
  net_client_t *client = (net_client_t *)arg;

  if (err != ERR_OK) {
    return client_abort(client);
  }

  client->state = NET_CONNECTED;
  client->backoff_ms = MIN_BACKOFF_MS;

  if (client->out_conn_ptr != NULL) {
    *(client->out_conn_ptr) = (hal_net_conn_t)tpcb;
  }

  return ERR_OK;
}

static err_t
tcp_client_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
  net_client_t *client = (net_client_t *)arg;

  cyw43_arch_lwip_check();

  if (p == NULL) {
    printf("TCP connection closed by remote, reconnecting\n");
    return client_close(client);
  }

  if (err != ERR_OK || p->tot_len > BUF_LEN - client->buffer_len) {
    pbuf_free(p);
    return client_abort(client);
  }

  client->buffer_len += pbuf_copy_partial(p, client->buffer + client->buffer_len, p->tot_len, 0);
  tcp_recved(tpcb, p->tot_len);
  pbuf_free(p);

  uint16_t offset = 0;
  while ((uint32_t)(client->buffer_len - offset) >= HEADER_LEN) {
    packet_t *pkt = (packet_t *)(client->buffer + offset);
    const uint32_t total_needed = HEADER_LEN + pkt->header.length;

    if (total_needed > BUF_LEN) {
      return client_abort(client);
    }

    if (offset + total_needed > client->buffer_len) {
      break;
    }

    dispatch(pkt, total_needed, tpcb);
    offset += total_needed;
  }

  if (offset > 0) {
    memmove(client->buffer, client->buffer + offset, client->buffer_len - offset);
    client->buffer_len -= offset;
  }

  return ERR_OK;
}

static void
client_open(net_client_t *client)
{
  client->tcp_pcb = tcp_new_ip_type(IP_GET_TYPE(&client->remote_addr));
  if (client->tcp_pcb == NULL) {
    client_disconnected(client);
    return;
  }

  tcp_arg(client->tcp_pcb, client);
  tcp_recv(client->tcp_pcb, tcp_client_recv);
  tcp_err(client->tcp_pcb, tcp_client_err);

  client->buffer_len = 0;
  client->state = NET_CONNECTING;

  if (tcp_connect(client->tcp_pcb, &client->remote_addr, TCP_PORT, tcp_client_connected) != ERR_OK) {
    client_abort(client);
  }
}

static void
client_step(net_client_t *client)
{
  if (client->state == NET_DISCONNECTED && hal_system_get_time_us() >= client->next_try_us) {
    client_open(client);
  }
}

static int
network_task(void)
{
  bool all_connected = true;

  hal_network_lock();
  for (uint8_t i = 0; i < client_count; i++) {
    client_step(&clients[i]);
    if (clients[i].state != NET_CONNECTED) {
      all_connected = false;
    }
  }

  if (all_connected) {
    disable_task(&network_task_ctx);
  }
  hal_network_unlock();

  return NETWORK_TASK_TIMEOUT_MS;
}

REGISTER_TASK("Network task", NETWORK_TASK_TIMEOUT_MS, network_task, NULL, true);

bool
hal_network_init_and_connect(const char* ip_addr, hal_net_conn_t *out_ptr)
{
  if (client_count >= MAX_CLIENTS) {
    return false;
  }

  net_client_t *client = &clients[client_count];
  memset(client, 0, sizeof(*client));

  if (!ip4addr_aton(ip_addr, &client->remote_addr)) {
    return false;
  }

  client->state = NET_DISCONNECTED;
  client->backoff_ms = MIN_BACKOFF_MS;
  client->next_try_us = 0;
  client->out_conn_ptr = out_ptr;
  if (out_ptr != NULL) {
    *out_ptr = NULL;
  }

  hal_network_lock();
  client_count++;
  hal_network_unlock();

  while (true) {
    hal_network_lock();
    client_step(client);
    const bool connected = (client->state == NET_CONNECTED);
    hal_network_unlock();

    if (connected) {
      return true;
    }

    hal_system_tight_loop();
  }
}

bool
hal_network_send(hal_net_conn_t conn, const void *data, uint16_t len)
{
  struct tcp_pcb *tpcb = (struct tcp_pcb *)conn;

  if (tpcb == NULL || tcp_sndbuf(tpcb) < len) {
    printf("Error: TCP send buffer full, dropping %u bytes\n", len);
    return false;
  }

  const err_t err = tcp_write(tpcb, data, len, TCP_WRITE_FLAG_COPY);
  if (err != ERR_OK) {
    printf("Error: tcp_write failed (%d)\n", err);
    return false;
  }

  return true;
}

uint32_t
hal_network_get_ip_v4(void)
{
  struct netif *n = &cyw43_state.netif[CYW43_ITF_STA];
  return netif_ip4_addr(n)->addr;
}

void
hal_network_lock(void)
{
  cyw43_arch_lwip_begin();
}

void
hal_network_unlock(void)
{
  cyw43_arch_lwip_end();
}

void
hal_network_flush(hal_net_conn_t conn)
{
  struct tcp_pcb *tpcb = (struct tcp_pcb *)conn;
  if (tpcb != NULL) {
    tcp_output(tpcb);
  }
}