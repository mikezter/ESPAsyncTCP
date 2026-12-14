// Scenarios against the real src/ESPAsyncTCP.cpp + fake lwIP (fake_lwip.cpp). One scenario per process run
// (ASan aborts on the first error). Exit 0 = clean, 1 = behavioural check failed.
#include "ESPAsyncTCP.h"
#include "fake_lwip.h"
#include <cstdio>
#include <cstring>
#include <string>

static int n_connect, n_error, n_disconnect;
static err_t last_error;
static bool deleting;            // set while `delete c` runs
static int cb_during_delete;     // user callbacks fired from inside the destructor

static AsyncClient *make() {
  AsyncClient *c = new AsyncClient();
  c->onConnect([](void *, AsyncClient *) { ++n_connect; });
  c->onError([](void *, AsyncClient *, err_t e) { ++n_error; last_error = e; if (deleting) ++cb_during_delete; });
  c->onDisconnect([](void *, AsyncClient *) { ++n_disconnect; if (deleting) ++cb_during_delete; });
  return c;
}
static void del(AsyncClient *c) { deleting = true; delete c; deleting = false; }
static const IPAddress IP(10, 255, 255, 1);

static int fails;
#define CHECK(cond) do { if (!(cond)) { printf("  CHECK FAILED: %s\n", #cond); ++fails; } } while (0)

// Final sweep: whatever lwIP still owns times out; must not reach freed clients and nothing may leak.
static int finish() {
  fake::timeout_all();
  if (fake::live_pcbs) printf("  LEAK: %d pcb(s) never freed\n", fake::live_pcbs);
  CHECK(fake::live_pcbs == 0);
  printf("  connect=%d error=%d disconnect=%d\n", n_connect, n_error, n_disconnect);
  return fails ? 1 : 0;
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  std::string t = argc > 1 ? argv[1] : "";
  printf("[%s]\n", t.c_str());
  if (t == "del_synack") {             // (1) connect, delete, then SYN-ACK arrives
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    del(c);
    fake::synack_all();
    CHECK(n_connect == 0);
  } else if (t == "del_timeout") {     // (2) connect, delete, then the connect times out
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    del(c);
    fake::timeout_all();
    CHECK(n_error == 0);
  } else if (t == "del_rst") {         // (2b) connect, delete, then RST (port closed)
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    del(c);
    fake::rst_all();
  } else if (t == "synack_del") {      // (3) control: connect, SYN-ACK, delete
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    fake::synack_all();
    CHECK(n_connect == 1);
    CHECK(c->connected());
    CHECK(!c->connecting());
    del(c);
  } else if (t == "timeout_del") {     // (4) control: connect, timeout (client alive), delete
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    fake::timeout_all();
    CHECK(n_error == 1 && last_error == ERR_ABRT && n_disconnect == 1);
    CHECK(!c->connecting());
    del(c);
  } else if (t == "rst_del") {         // (4b) control: connect, RST (client alive), delete
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    fake::rst_all();
    CHECK(n_error == 1 && last_error == ERR_RST);
    del(c);
  } else if (t == "del_in_ondisconnect") {  // (4c) delete from onDisconnect after a timeout (common pattern)
    AsyncClient *c = new AsyncClient();
    c->onDisconnect([](void *, AsyncClient *cl) { ++n_disconnect; delete cl; });
    CHECK(c->connect(IP, 80));
    fake::timeout_all();
    CHECK(n_disconnect == 1);
  } else if (t == "connect_fail") {    // (5) tcp_connect() != ERR_OK -> pcb must not leak
    fake::connect_result = ERR_RTE;
    AsyncClient *c = make();
    CHECK(!c->connect(IP, 80));
    del(c);
  } else if (t == "del_close_fails") { // (6) delete while connecting, tcp_close fails -> tcp_abort fallback
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    fake::close_fails = true;
    del(c);
    fake::close_fails = false;
    CHECK(cb_during_delete == 0);
    fake::synack_all();
  } else if (t == "close_while_connecting") {  // close() during the handshake is deferred until connected
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    c->close();
    fake::synack_all();
    CHECK(n_connect == 1);
    fake::poll_all();                // tcp_poll: the deferred close runs
    CHECK(n_disconnect == 1);
    CHECK(!c->connected());
    del(c);
  } else if (t == "double_connect") {  // (9) second connect() while the first is pending
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    CHECK(!c->connect(IP, 80));
    CHECK(c->connecting());
    fake::synack_all();
    CHECK(n_connect == 1);
    del(c);
  } else if (t == "parallel_clients") {  // two clients connect at once; one is given up on
    AsyncClient *a = make();
    AsyncClient *b = make();
    CHECK(a->connect(IP, 80));
    CHECK(b->connect(IP, 81));
    del(a);
    fake::synack_all();
    CHECK(n_connect == 1);
    CHECK(b->connected());
    del(b);
  } else if (t == "reconnect") {       // (10) connect, timeout, connect again, SYN-ACK, delete
    AsyncClient *c = make();
    CHECK(c->connect(IP, 80));
    fake::timeout_all();
    CHECK(c->connect(IP, 80));
    fake::synack_all();
    CHECK(n_connect == 1 && c->connected());
    del(c);
  } else if (t == "dns_connect_del") { // (11) connect(host) resolved from cache -> connect(IP); delete
    AsyncClient *c = make();
    CHECK(c->connect("example.invalid", 80));
    del(c);
    fake::synack_all();
    CHECK(n_connect == 0);
  } else {
    printf("unknown scenario\n");
    return 2;
  }
  return finish();
}
