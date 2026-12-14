// Minimal Arduino Stream stub for host builds.
#pragma once
#include <stdarg.h>
#include <stdio.h>
class Stream {
 public:
  size_t printf(const char *fmt, ...) { va_list ap; va_start(ap, fmt); int n = vprintf(fmt, ap); va_end(ap); return n; }
};
