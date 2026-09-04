#include "utils.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <list>
#include <mutex>
#include <string>

#include <dlfcn.h>
#include <link.h>

int library_callback(struct dl_phdr_info *info, size_t, void *data){
  LibrarySearchData *search = static_cast<LibrarySearchData *>(data);


  if (!info->dlpi_name) {
    return 0;
  }


  /*
   * Exact match.
   */
  if (std::strcmp(info->dlpi_name, search->name) == 0){
    search->base = static_cast<uintptr_t>(info->dlpi_addr);
    return 1;
  }


  /*
   * Basename match.
   *
   * /data/app/.../libfoo.so
   *
   * matches:
   *
   * libfoo.so
   */
  const char *slash = std::strrchr(info->dlpi_name, '/');


  if (slash) {
    const char *basename = slash + 1;


    if (std::strcmp(basename, search->name) == 0){
      search->base = static_cast<uintptr_t>(info->dlpi_addr);
      return 1;
    }
  }


  return 0;
}

uintptr_t get_library_base(const char *library) {
  if (!library || !library[0]) {
    return 0;
  }

  LibrarySearchData data;
  data.name = library;
  data.base = 0;

  dl_iterate_phdr(library_callback,&data);
  return data.base;
}

uintptr_t get_address(const char *library, uintptr_t offset) {
  uintptr_t base = get_library_base(library);

  if (!base) {
    return 0;
  }

  return base + offset;
}