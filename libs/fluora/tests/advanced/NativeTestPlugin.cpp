#include "fluora/native/abi/plugin.h"

namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL start(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL finish(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) { return FLUORA_NATIVE_OK; }

FluoraNativeStatus FLUORA_NATIVE_CALL echo(
  void*, const FluoraNativeHost* host, const FluoraSessionId session, const FluoraCallId call,
  const FluoraValueId* arguments, const uint32_t count, FluoraValueId* result, FluoraNativeError* error)
{
  if (count != 1) return FLUORA_NATIVE_ARGUMENT;
  return host->retain(session, call, arguments[0], result, error);
}

constexpr FluoraNativeFunction functions[] = {
  {
    .size = sizeof(FluoraNativeFunction),
    .arity = 1,
    .name = {
      .data = "nativeEcho",
      .size = 10
    },
    .invoke = echo
  }
};

const FluoraNativePlugin plugin = {
  .version = NATIVE_PLUGIN_VERSION,
  .size = sizeof(FluoraNativePlugin),
  .requiredCapabilities = FLUORA_NATIVE_SCALARS,
  .optionalCapabilities = 0,
  .functionCount = 1,
  .reserved = 0,
  .functions = functions,
  .start = start,
  .finish = finish
};
}

#ifndef NATIVE_PLUGIN_NO_ENTRY
extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInit() {
  return &plugin;
}
#endif
