#include "fluora/native/abi/plugin.h"

namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL start(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL finish(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL echo(void*, const FluoraNativeHost* host, FluoraSessionId session, FluoraCallId call,
                                         const FluoraValueId* arguments, uint32_t count, FluoraValueId* result, FluoraNativeError* error) {
  if (count != 1) return FLUORA_NATIVE_ARGUMENT;
  return host->retain(session, call, arguments[0], result, error);
}
const FluoraNativeFunction functions[] = {{sizeof(FluoraNativeFunction), 1, {"nativeEcho", 10}, echo}};
const FluoraNativePlugin plugin = {NATIVE_PLUGIN_VERSION, sizeof(FluoraNativePlugin), FLUORA_NATIVE_SCALARS, 0, 1, 0, functions, start, finish};
}

#ifndef NATIVE_PLUGIN_NO_ENTRY
extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInit() {
  return &plugin;
}
#endif
