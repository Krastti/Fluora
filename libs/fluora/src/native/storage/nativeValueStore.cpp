#include "native/storage/nativeValueStore.h"
#include "native/loading/nativePluginDescriptor.h"
#include "native/errors/nativeError.h"

#include <limits>
#include <utility>

namespace fluora {
namespace {

uint64_t requiredCapability(const Value& value) {
  if (std::holds_alternative<ArrayValue>(value)) {
    return FLUORA_NATIVE_ARRAYS;
  }
  if (std::holds_alternative<StructValue>(value)) {
    return FLUORA_NATIVE_STRUCTS;
  }
  if (std::holds_alternative<ResourceValue>(value)) {
    return FLUORA_NATIVE_RESOURCES;
  }
  return FLUORA_NATIVE_SCALARS;
}

}

NativeValueStore::NativeValueStore(FluoraNativeLimits limits) : limits(limits) {}

uint64_t NativeValueStore::measure(const Value& value, uint32_t depth) const {
  if (depth > limits.valueDepth) {
    throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел глубины значения");
  }
  uint64_t size = 0;
  const auto add = [&](uint64_t amount) {
    if (amount > limits.contentBytes || size > limits.contentBytes - amount) {
      throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел общего содержимого");
    }
    size += amount;
  };
  if (std::holds_alternative<double>(value) || std::holds_alternative<int>(value)) {
    add(sizeof(double));
  } else if (std::holds_alternative<bool>(value)) {
    add(sizeof(uint32_t));
  } else if (const auto* text = std::get_if<std::string>(&value)) {
    if (text->size() > limits.stringBytes) {
      throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел строки");
    }
    add(text->size());
  } else if (const auto* array = std::get_if<ArrayValue>(&value)) {
    if (array->elements.size() > limits.arrayElements) {
      throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел массива");
    }
    for (const auto& item : array->elements) {
      if (std::holds_alternative<ArrayValue>(item)) {
        throw NativeError(FLUORA_NATIVE_ARGUMENT, "native ABI поддерживает только плоские массивы");
      }
      add(sizeof(FluoraValueId));
      add(measure(elementValue(item), depth + 1));
    }
  } else if (const auto* structure = std::get_if<StructValue>(&value)) {
    const auto& instance = structure->get();
    if (instance.typeName.size() > limits.nameBytes || instance.fields.size() > limits.fields) {
      throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел структуры");
    }
    add(instance.typeName.size());
    for (const auto& key : instance.fields.keys()) {
      if (key.size() > limits.nameBytes) {
        throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел имени поля");
      }
      const auto& field = instance.fields.at(key);
      if (std::holds_alternative<ArrayValue>(field)) {
        throw NativeError(FLUORA_NATIVE_ARGUMENT, "массив в поле структуры");
      }
      add(key.size());
      add(sizeof(FluoraValueId));
      add(measure(field, depth + 1));
    }
  } else if (std::holds_alternative<ResourceValue>(value)) {
    add(sizeof(ResourceValue));
  } else {
    throw NativeError(FLUORA_NATIVE_ARGUMENT, "служебное значение не передаётся модулю");
  }
  return size;
}

FluoraValueId NativeValueStore::add(const Value& value, NativeCallContext& call, bool retained) {
  const auto required = requiredCapability(value);
  if (!(call.module.capabilities & required)) {
    throw NativeError(FLUORA_NATIVE_COMPATIBILITY, "вид значения не согласован");
  }
  const auto validateKinds = [&](const auto& self, const Value& item, uint32_t depth) -> void {
    if (depth > limits.valueDepth) {
      throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел глубины значения");
    }
    const auto capability = requiredCapability(item);
    if (!(call.module.capabilities & capability)) {
      throw NativeError(FLUORA_NATIVE_COMPATIBILITY, "вложенный вид значения не согласован");
    }
    if (const auto* structure = std::get_if<StructValue>(&item)) {
      const auto& fields = structure->get().fields;
      for (const auto& key : fields.keys()) {
        self(self, fields.at(key), depth + 1);
      }
    }
  };
  validateKinds(validateKinds, value, 0);
  const auto size = measure(value);
  if (live >= limits.values || size > limits.contentBytes ||
      bytes > limits.contentBytes - size || next == std::numeric_limits<FluoraValueId>::max()) {
    throw NativeError(FLUORA_NATIVE_ARGUMENT, "предел хранилища значений");
  }
  UniquePtr<Record> record(new Record{value, &call.module, call.id, size, retained});
  const auto id = ++next;
  records.insert(id, std::move(record));
  bytes += size;
  ++live;
  return id;
}

const Value& NativeValueStore::get(FluoraValueId id, NativeCallContext& call) const {
  const auto* record = records.find(id);
  if (!record || !*record || (*record)->module != &call.module ||
      (!(*record)->retained && (*record)->frame != call.id)) {
    throw NativeError(FLUORA_NATIVE_ARGUMENT, "чужое или освобождённое значение");
  }
  return (*record)->value;
}

FluoraValueId NativeValueStore::retain(FluoraValueId id, NativeCallContext& call) {
  return add(get(id, call), call, true);
}

void NativeValueStore::release(FluoraValueId id, NativeCallContext& call) {
  (void)get(id, call);
  auto& record = records.at(id);
  if (!record->retained) {
    throw NativeError(FLUORA_NATIVE_ARGUMENT, "release требует удержанное значение");
  }
  bytes -= record->bytes;
  --live;
  records.remove(id);
}

void NativeValueStore::endFrame(FluoraCallId id) noexcept {
  auto it = records.begin();
  while (it != records.end()) {
    const auto key = it->first;
    auto& record = it->second;
    const bool erase = record->frame == id && !record->retained;
    // Продвигаем итератор до удаления текущей записи
    ++it;
    if (erase) {
      bytes -= record->bytes;
      --live;
      records.remove(key);
    }
  }
}

void NativeValueStore::endModule(const NativePluginDescriptor& module) noexcept {
  auto it = records.begin();
  while (it != records.end()) {
    const auto key = it->first;
    auto& record = it->second;
    const bool erase = record->module == &module;
    // Продвигаем итератор до удаления текущей записи
    ++it;
    if (erase) {
      bytes -= record->bytes;
      --live;
      records.remove(key);
    }
  }
}

}
