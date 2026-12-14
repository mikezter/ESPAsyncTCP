# Host tests

`run.sh` builds the real `src/ESPAsyncTCP.cpp` with g++ and AddressSanitizer against a
small fake of the lwIP raw TCP API (`fake_lwip.cpp`, stubs in `stubs/`) and runs each
scenario of `test.cpp` in its own process. No hardware needed.

    test/host/run.sh            # VERBOSE=1 prints the log of a failing scenario

The fake follows lwIP 2.1.3 (`src/core/tcp.c`, `tcp_in.c`) where it matters for object
lifetimes:

- `tcp_close()` in SYN_SENT frees the pcb at once, without a callback
- `tcp_abort()` and a connect timeout free the pcb, then call `errf(arg, ERR_ABRT)`
- a RST calls `errf(arg, ERR_RST)`, then frees the pcb
- a failed `tcp_connect()` leaves the pcb with the caller
- events reach only pcbs lwIP still holds

Every pcb is its own heap object, so ASan reports any use of a freed pcb or of a freed
`AsyncClient` that lwIP still calls back. On the ESP8266 pcbs come from a pool and are
reused, so the same bugs corrupt another connection or crash much later instead.

Not covered: TLS (`ASYNC_TCP_SSL_ENABLED`), data transfer, `AsyncServer`, timers.
