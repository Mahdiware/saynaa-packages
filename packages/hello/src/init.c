#include "nativeapi.h"

EXPORT void greet(VM* vm) {
  setSlotString(vm, 0, "Hello dear user!, How are you!\n");
}

// Entry point
EXPORT Handle* ExportModule(VM* vm) {
  Handle* mylib2 = NewModule(vm, "hello");

  ModuleAddFunction(vm, mylib2, "greet", greet, 0, "greets the user");

  return mylib2;
}
