#include "nativeapi.h"

#include <string>
#include <vector>

void greet(VM* vm) {
  std::string message = "Hello dear user!, How are you!\n";

  // C++ code is completely fine here
  setSlotString(vm, 0, message.c_str());
}

// Entry point
EXTERN_C EXPORT Handle* ExportModule(VM* vm) {
  Handle* mylib2 = NewModule(vm, "hello");

  ModuleAddFunction(vm, mylib2, "greet", greet, 0, "greets the user");

  return mylib2;
}