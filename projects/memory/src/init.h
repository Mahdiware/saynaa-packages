
#pragma once

#include "nativeapi.h"

#define REGISTER_FN(module, name, fn, argc) \
  ModuleAddFunction(vm, module, name, fn, argc, DOCSTRING(fn))

#define ADD_METHOD(cls, name, fn, argc) \
  ClassAddMethod(vm, cls, name, fn, argc, DOCSTRING(fn));


// Returns the docstring of the function, which is a static const char* defined
// just above the function by the saynaa_function() macro below.
#define DOCSTRING(fn) __doc_##fn

// A macro to declare a function, with docstring, which is defined as
// __doc_<fn> = docstring; That'll used to generate function help text.
// [signature] is the function name and parameter names with type information.
// ex: `io.open(path:String, mode:String) -> io.File`
#define saynaa_function(fn, signature, docstring) \
  static const char* DOCSTRING(fn) = signature "\n\n" docstring; \
  static void fn(VM* vm)
