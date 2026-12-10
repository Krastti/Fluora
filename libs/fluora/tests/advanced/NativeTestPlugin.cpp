#include "fluora/native/plugin.h"

namespace {
int FLUORA_NATIVE_CALL echo(const FluoraNativeValue* arguments, size_t count,
                           FluoraNativeValue* result, FluoraNativeString* error) {
  if (count != 1) {
    *error = {"arity", 5};
    return 1;
  }
  *result = arguments[0];
  return 0;
}
const FluoraNativeFunction functions[] = {{"nativeEcho", 1, echo}};
const FluoraNativePlugin plugin = {NATIVE_PLUGIN_VERSION, sizeof(FluoraNativePlugin), 1, functions};
}

#ifndef NATIVE_PLUGIN_NO_ENTRY
extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInitV1() {
  return &plugin;
}

#endif
