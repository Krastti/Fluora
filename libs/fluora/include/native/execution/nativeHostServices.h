#ifndef FLUORA_NATIVE_HOST_SERVICES_H
#define FLUORA_NATIVE_HOST_SERVICES_H
#include "native/abi/plugin.h"
namespace fluora {
class NativeHostServices {
public:
  // Таблицы всех согласованных масок живут до завершения процесса
  static const FluoraNativeHost* table(uint64_t capabilities);
};
}
#endif
