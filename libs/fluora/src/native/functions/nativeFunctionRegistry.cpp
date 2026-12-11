#include "fluora/native/functions/nativeFunctionRegistry.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
#include <stdexcept>
#include <utility>
namespace minilang {
void NativeFunctionRegistry::clear() noexcept {
  while (packages) {
    auto previous = std::move(packages->previous);
    packages = std::move(previous);
  }
}
NativeFunctionRegistry::~NativeFunctionRegistry() { clear(); }
NativeFunctionRegistry& NativeFunctionRegistry::operator=(NativeFunctionRegistry&& other) noexcept {
  if (this != &other) { clear(); packages = std::move(other.packages); }
  return *this;
}
void NativeFunctionRegistry::add(UniquePtr<NativeFunction> function) {
  Array<UniquePtr<NativeFunction>> batch;
  batch.push_back(std::move(function));
  addPackage(std::move(batch));
}
void NativeFunctionRegistry::addPackage(Array<UniquePtr<NativeFunction>> functions, const NativePluginDescriptor* module) {
  UniquePtr<Package> package(new Package);
  package->module = module;
  for (auto& function : functions) {
    if (!function) throw std::invalid_argument("Ошибка регистрации: пустая native-функция");
    auto name = function->name();
    if (!NativePluginDescriptor::validName(name) || name == "readLine" || name == "readNumber" || name == "readText" || name == "writeText" || find(name) || package->functions.containsKey(name)) throw std::invalid_argument("Ошибка регистрации: имя уже занято или недопустимо: " + name);
    package->functions.insert(name, std::move(function));
  }
  package->previous = std::move(packages);
  packages = std::move(package);
}
const NativeFunction* NativeFunctionRegistry::find(const std::string& name) const {
  for (auto* package = packages.get(); package; package = package->previous.get()) {
    if (const auto* f = package->functions.find(name)) return f->get();
  }
  return nullptr;
}
Array<const NativePluginDescriptor*> NativeFunctionRegistry::modules() const {
  Array<const NativePluginDescriptor*> result;
  for (auto* p = packages.get(); p; p = p->previous.get()) if (p->module) result.push_back(p->module);
  Array<const NativePluginDescriptor*> ordered;
  for (std::size_t i = result.size(); i; --i) ordered.push_back(result[i - 1]);
  return ordered;
}
}
