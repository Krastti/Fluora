#ifndef FLUORA_NATIVE_ERROR_H
#define FLUORA_NATIVE_ERROR_H

#include "fluora/native/abi/plugin.h"
#include "ds/array/Array.h"
#include "fluora/runtime/runtimeDiagnostic.h"
#include <stdexcept>
#include <string>

namespace fluora {

class NativeError : public std::runtime_error, public RuntimeDiagnostic {
private:
    // Хранит собранное сообщение с ошибками очистки для возврата указателя из what()
    mutable std::string rendered;

public:

  // Формирует исключение с сообщением и относит неизвестный статус к категории EXTERNAL
  NativeError(FluoraNativeStatus status, const std::string& message);

  // Возвращает основное сообщение с ошибками очистки, а при сбое сборки — только основное
  const char* what() const noexcept override;

  // Хранит известную Fluora категорию ошибки для её обработки
  FluoraNativeStatus category;

  // Сохраняет исходный статус без замены неизвестного кода, чтобы не потерять причину ошибки
  FluoraNativeStatus originalStatus;

  // Хранит ошибки очистки, дополняющие основную ошибку без её замены
  Array<std::string> secondaryErrors;

  // Копирует заимствованные байты в строку, проверяя предел размера и наличие данных при ненулевой длине
  static std::string copyMessage(FluoraBytes message);

  // Превращает ненулевой статус ABI в исключение NativeError с копией сообщения
  static void check(FluoraNativeStatus status, const FluoraNativeError& error);
};

}
#endif
