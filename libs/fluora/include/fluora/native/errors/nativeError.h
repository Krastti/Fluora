#ifndef FLUORA_NATIVE_ERROR_H
#define FLUORA_NATIVE_ERROR_H

#include "fluora/native/abi/plugin.h"
#include "ds/array/Array.h"
#include <stdexcept>
#include <string>

namespace minilang {

class NativeError : public std::runtime_error {
private:
    mutable std::string rendered;

public:

  NativeError(FluoraNativeStatus status, std::string message);

  const char* what() const noexcept override;

  FluoraNativeStatus category;

  FluoraNativeStatus originalStatus;

  Array<std::string> secondaryErrors;

  static std::string copyMessage(FluoraBytes message);

  static void check(FluoraNativeStatus status, const FluoraNativeError& error);
};

}
#endif
