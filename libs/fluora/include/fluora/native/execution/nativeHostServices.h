#ifndef FLUORA_NATIVE_HOST_SERVICES_H
#define FLUORA_NATIVE_HOST_SERVICES_H
#include "fluora/native/abi/plugin.h"
namespace minilang {
class NativeHostServices {
public:
  // Таблицы всех согласованных масок живут до завершения процесса
  static const FluoraNativeHost* table(uint64_t capabilities);
};
}
#endif
