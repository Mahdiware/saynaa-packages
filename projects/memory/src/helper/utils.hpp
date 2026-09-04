#pragma once

#include <cstdint>
#include <cstring>
#include <string>

struct LibrarySearchData {
  const char *name;
  uintptr_t base;
};

uintptr_t get_library_base(const char *library);
uintptr_t get_address(const char *library, uintptr_t offset);