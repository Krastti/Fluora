#include "fluora/native/nativeFunctionRegistry.h"

#include <stdexcept>
#include <utility>

namespace minilang {

void NativeFunctionRegistry::add(UniquePtr<NativeFunction> function) {
  if (!function) throw std::invalid_argument("Ошибка регистрации: пустая native-функция");

  const auto name = function->name();

  if (name.empty()) throw std::invalid_argument("Ошибка регистрации: пустое имя native-функции");

  if (name == "readLine" || name == "readNumber" || name == "readText" || name == "writeText" || find(name)) {
    throw std::invalid_argument("Ошибка регистрации: имя уже занято: " + name);
  }

  functions.insert(name, std::move(function));
}

const NativeFunction* NativeFunctionRegistry::find(const std::string& name) const {
  const auto* function = functions.find(name);
  return function ? function->get() : nullptr;
}

}
