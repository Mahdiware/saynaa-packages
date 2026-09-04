#include "init.h"
#include "helper/memory.h"
#include "helper/ARMStub.hpp"
#include "helper/utils.hpp"

#include "KittyMemory/MemoryPatch.h"

#if defined(__aarch64__)
#include "And64InlineHook/And64InlineHook.hpp"
#else
#include "Substrate/SubstrateHook.h"
#include "Substrate/CydiaSubstrate.h"
#endif

#include <new>

struct Patch {
  uintptr_t address = 0;
  MemoryPatch mpatch;
  ARMStub stub;
  bool applied = false;
  bool initialized = false;
};

void* _newPatch(VM* vm) {
  void* memory = Realloc(vm, NULL, sizeof(Patch));

  if (!memory)
    return NULL;

  return new (memory) Patch{};
}

void _deletePatch(VM* vm, void* ptr) {
  if (!ptr)
    return;

  static_cast<Patch*>(ptr)->~Patch();
  Realloc(vm, ptr, 0);
}

// --- Helper for ARMStub Patching ---
static void applyARMStub(VM* vm, Patch* thiz, ARMStub& stub) {
  setSlotBool(vm, 0, false);
  
  if (thiz == NULL || thiz->address == 0)
    return;
    
  if (!thiz->initialized) {
    MemoryPatch mpatch = MemoryPatch::createWithHex(thiz->address, stub.hex());
    if (!mpatch.isValid())
      return;

    thiz->mpatch = std::move(mpatch);
    thiz->initialized = true;
    setSlotBool(vm, 0, true);
  }
}

// --- Base Patch Methods ---
saynaa_function(_patchInit, "memory.Patch._init(libname:String, offset:Number)",
                "Initialize a patch instance with [libname, offset].") {
  const char* libname;
  double offset;

  if (!ValidateSlotString(vm, 1, &libname, NULL))
    return;

  if (!ValidateSlotNumber(vm, 2, &offset))
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  if (thiz->initialized)
    return;

  uintptr_t address = get_address(libname, (uintptr_t)offset);
  if (!address) {
    return;
  }
  
  thiz->address = address;
}

saynaa_function(_patchGetter, "memory.Patch._getter()", "") {
  const char* name = GetSlotString(vm, 1, NULL);
  Patch* thiz = (Patch*) GetThis(vm);
  if (strcmp("address", name) == 0) {
    setSlotNumber(vm, 0, thiz->address);
  } else if (strcmp("applied", name) == 0) {
    setSlotBool(vm, 0, thiz->applied);
  }
}

saynaa_function(_patchSetter, "memory.Patch._setter()", "") {
  const char* name = GetSlotString(vm, 1, NULL);
  Patch* thiz = (Patch*) GetThis(vm);
  if (strcmp("address", name) == 0) {
    double address;
    if (!ValidateSlotNumber(vm, 2, &address))
      return;
    thiz->address = (uintptr_t) address;
  }
}

saynaa_function(_patchSetBytes, "memory.Patch.setBytes(hex_bytes:String)", "") {
  const char* hex_bytes;
  setSlotBool(vm, 0, false);
  
  if (!ValidateSlotString(vm, 1, &hex_bytes, NULL))
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  
  if (thiz == NULL || thiz->address == 0)
    return;
  
  if (!thiz->initialized) {
    MemoryPatch mpatch = MemoryPatch::createWithHex(thiz->address, std::string(hex_bytes));
    if (!mpatch.isValid())
      return;

    thiz->mpatch = std::move(mpatch);
    thiz->initialized = true;
    setSlotBool(vm, 0, true);
  }
}

// --- ARMStub API Methods ---
saynaa_function(_patchSetVoid, "memory.Patch.setVoid()", "") {
  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setVoid();
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetBool, "memory.Patch.setBool(value:Bool)", "") {
  bool value;
  if (!ValidateSlotBool(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setBool(value);
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetInteger, "memory.Patch.setInteger(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setInteger(static_cast<int32_t>(value));
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetUnsignedInteger, "memory.Patch.setUnsignedInteger(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setUnsignedInteger(static_cast<uint32_t>(value));
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetLong, "memory.Patch.setLong(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setLong(static_cast<int64_t>(value));
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetUnsignedLong, "memory.Patch.setUnsignedLong(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setUnsignedLong(static_cast<uint64_t>(value));
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetPointer, "memory.Patch.setPointer(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setPointer(static_cast<uintptr_t>(value));
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetFloat, "memory.Patch.setFloat(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setFloat(static_cast<float>(value));
  applyARMStub(vm, thiz, thiz->stub);
}

saynaa_function(_patchSetDouble, "memory.Patch.setDouble(value:Number)", "") {
  double value;
  if (!ValidateSlotNumber(vm, 1, &value)) 
    return;

  Patch* thiz = (Patch*) GetThis(vm);
  thiz->stub.setDouble(value);
  applyARMStub(vm, thiz, thiz->stub);
}

// --- Action Methods ---
saynaa_function(_patchModify, "memory.Patch.modify()", "") {
  setSlotBool(vm, 0, false);

  Patch* thiz = (Patch*) GetThis(vm);
  if (thiz == NULL)
    return;

  if (!thiz->initialized)
    return;

  if (!thiz->applied) {
    if (!thiz->mpatch.Modify())
      return;
    thiz->applied = true;
  }

  setSlotBool(vm, 0, true);
}

saynaa_function(_patchRestore, "memory.Patch.restore()", "") {
  setSlotBool(vm, 0, false);

  Patch* thiz = (Patch*) GetThis(vm);
  if (thiz == NULL)
    return;

  if (!thiz->initialized)
    return;
  
  if (thiz->applied) {
    if (!thiz->mpatch.Restore())
      return;
    thiz->applied = false;
  }
  
  setSlotBool(vm, 0, true);
}

saynaa_function(_patchFunc, "patch(libname:String, offset:Number, hex_bytes:String)", "") {
  const char* libname;
  double offset;
  const char* hex_bytes;

  setSlotBool(vm, 0, false);

  if (!ValidateSlotString(vm, 1, &libname, NULL))
    return;

  if (!ValidateSlotNumber(vm, 2, &offset))
    return;

  if (!ValidateSlotString(vm, 3, &hex_bytes, NULL))
    return;

  setSlotBool(vm, 0, memory_patch(libname, (uintptr_t)offset, hex_bytes));
}

// --- Entry point ---
EXTERN_C EXPORT Handle* ExportModule(VM* vm) {
  Handle* memory = NewModule(vm, "memory");

  REGISTER_FN(memory, "patch", _patchFunc, 3);

  Handle* cls_patch = NewClass(vm, "Patch", NULL, memory, _newPatch, _deletePatch, NULL);
  ADD_METHOD(cls_patch, "_init", _patchInit, 2);
  ADD_METHOD(cls_patch, "_getter", _patchGetter, 1);
  ADD_METHOD(cls_patch, "_setter", _patchSetter, 2);
  
  // Bytes setup
  ADD_METHOD(cls_patch, "setBytes", _patchSetBytes, 1);
  
  // ARMStub specific setups
  ADD_METHOD(cls_patch, "setVoid", _patchSetVoid, 0);
  ADD_METHOD(cls_patch, "setBool", _patchSetBool, 1);
  ADD_METHOD(cls_patch, "setInteger", _patchSetInteger, 1);
  ADD_METHOD(cls_patch, "setUnsignedInteger", _patchSetUnsignedInteger, 1);
  ADD_METHOD(cls_patch, "setLong", _patchSetLong, 1);
  ADD_METHOD(cls_patch, "setUnsignedLong", _patchSetUnsignedLong, 1);
  ADD_METHOD(cls_patch, "setPointer", _patchSetPointer, 1);
  ADD_METHOD(cls_patch, "setFloat", _patchSetFloat, 1);
  ADD_METHOD(cls_patch, "setDouble", _patchSetDouble, 1);

  // Modifiers
  ADD_METHOD(cls_patch, "modify", _patchModify, 0);
  ADD_METHOD(cls_patch, "restore", _patchRestore, 0);

  releaseHandle(vm, cls_patch);

  return memory;
}