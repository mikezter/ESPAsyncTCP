#!/usr/bin/env bash
# Builds src/ESPAsyncTCP.cpp on the host against a fake lwIP with AddressSanitizer and runs
# every scenario in its own process. Exit 0 = all scenarios clean.
set -u
cd "$(dirname "$0")"
CXX=${CXX:-g++}
BUILD=${BUILD:-build}
SCENARIOS="del_synack del_timeout del_rst del_close_fails parallel_clients connect_fail double_connect dns_connect_del
           synack_del timeout_del rst_del del_in_ondisconnect close_while_connecting reconnect"
mkdir -p "$BUILD"
$CXX -std=gnu++17 -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Istubs -I../../src -I. ../../src/ESPAsyncTCP.cpp fake_lwip.cpp test.cpp -o "$BUILD/host_test" || exit 2
failed=0
for s in $SCENARIOS; do
  log="$BUILD/$s.log"
  if ASAN_OPTIONS=detect_leaks=1 "$BUILD/host_test" "$s" > "$log" 2>&1; then
    printf '  %-24s ok\n' "$s"
  else
    failed=$((failed + 1))
    printf '  %-24s FAIL %s\n' "$s" "$(grep -m1 -oE 'ERROR: [A-Za-z]+Sanitizer: [a-z-]+|CHECK FAILED: .*|LEAK: .*' "$log")"
    [ -n "${VERBOSE:-}" ] && cat "$log"
  fi
done
echo "$failed scenario(s) failed"
[ $failed -eq 0 ]
