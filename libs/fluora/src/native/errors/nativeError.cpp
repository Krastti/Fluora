#include "fluora/native/errors/nativeError.h"
#include <utility>
namespace minilang {

NativeError::NativeError(const FluoraNativeStatus status, const std::string& message)
  : std::runtime_error("Ошибка native [" + std::to_string(status >= 1 && status <= 9 ? status : 6) + "]: " +
      (message.empty() ? "операция завершилась без сообщения" : message)),
    category(status >= 1 && status <= 9 ? status : 6), originalStatus(status) {}

const char* NativeError::what() const noexcept {
  if (!secondaryErrors.size()) return std::runtime_error::what();
  try {
    rendered = std::runtime_error::what();
    for (const auto& error : secondaryErrors) rendered += "\nОшибка очистки: " + error;
    return rendered.c_str();
  } catch (...) {
    return std::runtime_error::what();
  }
}
std::string NativeError::copyMessage(const FluoraBytes message) {
  if ((!message.data && message.size) || message.size > 16777216) return "некорректное сообщение модуля";
  return message.size ? std::string(message.data, static_cast<std::size_t>(message.size)) : std::string{};
}

void NativeError::check(FluoraNativeStatus status, const FluoraNativeError& error) {
  if (status) throw NativeError(status, copyMessage(error.message));
}
}
