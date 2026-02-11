#include "nativeapi.h"

EXPORT void greet(VM* vm) {
  const char* name;
  if (!ValidateSlotString(vm, 1, &name, NULL))
    return;
  printf("Hello %s!, How are you!\n", name);
}

// Entry point
EXPORT Handle* ExportModule(VM* vm) {
  Handle* mylib2 = NewModule(vm, "hello");

  ModuleAddFunction(vm, mylib2, "greet", greet, 1, "greets the user");

  return mylib2;
}
