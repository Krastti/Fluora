#include "fluora/native/plugin.h"

#include <cstddef>

namespace {
int FLUORA_NATIVE_CALL nativeSquare(const FluoraNativeValue* arguments, const std::size_t count,
                                   FluoraNativeValue* result, FluoraNativeString* error) {
  if (!result || !error) return 1;
  *error = {};
  if (count != 1 || !arguments) {
    constexpr char message[] = "nativeSquare expects one argument";
    // Литерал живёт до выгрузки модуля, поэтому хост успеет скопировать сообщение
    *error = {.data = "nativeSquare expects one argument", .size = sizeof(message) - 1};
    return 1;
  }
  if (arguments[0].type != FLUORA_NATIVE_NUMBER) {
    constexpr char message[] = "nativeSquare expects a number";
    *error = {.data = "nativeSquare expects a number", .size = sizeof(message) - 1};
    return 1;
  }
  *result = {};
  result->type = FLUORA_NATIVE_NUMBER;
  result->number = arguments[0].number * arguments[0].number;
  return 0;
}

constexpr FluoraNativeFunction functions[] = {{.name = "nativeSquare", .arity = 1, .invoke = nativeSquare}};
const FluoraNativePlugin plugin = {.version = 1, .size = sizeof(FluoraNativePlugin), .count = 1, .functions = functions};
}

extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInitV1() {
  return &plugin;
}
