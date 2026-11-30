#pragma once

#include <cstddef>
#include <cstring>

namespace thermo {

inline void copyText(char* destination, size_t capacity, const char* source) {
  if (capacity == 0) return;
  if (source == nullptr) source = "";
  std::strncpy(destination, source, capacity - 1);
  destination[capacity - 1] = '\0';
}

}
