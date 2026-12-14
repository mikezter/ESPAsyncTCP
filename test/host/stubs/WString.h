// Minimal Arduino String stub for host builds.
#pragma once
#include <string>
class String {
  std::string _s;
 public:
  String() {}
  String(const char *s) : _s(s ? s : "") {}
  String &operator=(const char *s) { _s = s ? s : ""; return *this; }
  unsigned int length() const { return _s.size(); }
  const char *c_str() const { return _s.c_str(); }
};
