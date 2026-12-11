#include "fluora/native/abi/plugin.h"

namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL start(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL finish(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL nativeSquare(void*, const FluoraNativeHost* host, FluoraSessionId session, FluoraCallId call,
                                                 const FluoraValueId* arguments, uint32_t count, FluoraValueId* result, FluoraNativeError* error) {
  if (!result || !error) return FLUORA_NATIVE_ARGUMENT;
  *error = {};
  if (count != 1 || !arguments) {
    error->message = {"nativeSquare expects one argument", 33};
    return FLUORA_NATIVE_ARGUMENT;
  }
  double value;
  const auto status = host->readNumber(session, call, arguments[0], &value, error);
  if (status != FLUORA_NATIVE_OK) return status;
  return host->makeNumber(session, call, value * value, result, error);
}
const FluoraNativeFunction functions[] = {{sizeof(FluoraNativeFunction), 1, {"nativeSquare", 12}, nativeSquare}};
const FluoraNativePlugin plugin = {2, sizeof(FluoraNativePlugin), FLUORA_NATIVE_SCALARS, 0, 1, 0, functions, start, finish};
}

extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInit() {
  return &plugin;
}
