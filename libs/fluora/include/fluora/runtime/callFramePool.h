#ifndef DATASTRUCTURES_CALL_FRAME_POOL_H
#define DATASTRUCTURES_CALL_FRAME_POOL_H

#include "ds/array/Array.h"
#include "ds/dict/Dict.h"
#include "smart_pointers/UniquePtr.h"
#include "fluora/ast/localSlot.h"
#include "fluora/runtime/value.h"

#include <cstddef>
#include <string>

namespace minilang {

class CallFrame {
public:
  CallFrame() = default;
  CallFrame(const CallFrame&) = delete;
  CallFrame& operator=(const CallFrame&) = delete;
  enum class BindingKind { Inactive, Local, Global };

  struct Binding {
    Value value = 0.0;
    BindingKind kind = BindingKind::Inactive;
    bool constant = false;
  };

  // Области циклов вызывающей функции не видны новому кадру
  std::size_t firstLoopScope = 0;

  Binding* find(const std::string& name, std::size_t slot = ast::noLocalSlot);
  [[nodiscard]] const Binding* find(const std::string& name, std::size_t slot = ast::noLocalSlot) const;

  // Возвращает сохранённую ячейку имени или создаёт новую со стабильным адресом
  Binding& prepare(const std::string& name, std::size_t slot = ast::noLocalSlot);

  // Связывает слоты текущего вызова с ячейками кадра. nullptr оставляет поиск по именам
  void useSlots(const Array<std::string>* names);

  // Освобождает значения вызова, сохраняя таблицу имён и ячейки для повторного использования
  void release() noexcept;

private:
  Dict<std::string, std::size_t> indices;
  Array<UniquePtr<Binding>> bindings;
  struct Slot {
    std::string name;
    std::size_t bindingIndex;
  };

  // Пул сохраняет только имена и индексы, не указатели на AST или значения
  Array<Slot> slots;
  std::size_t activeSlotCount = 0;

  [[nodiscard]] const std::size_t* findIndex(const std::string& name, std::size_t slot) const;
  std::size_t prepareIndex(const std::string& name);
};

class CallFramePool {
public:
  CallFramePool() = default;
  CallFramePool(const CallFramePool&) = delete;
  CallFramePool& operator=(const CallFramePool&) = delete;

  class Lease {
  public:
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;
    ~Lease();
    CallFrame& frame() noexcept;

  private:
    friend class CallFramePool;
    Lease(CallFramePool& pool, CallFrame& frame) noexcept;
    CallFramePool& pool;
    CallFrame& borrowedFrame;
  };

  // Каждый активный вызов занимает отдельный кадр; Lease возвращает его при любом выходе
  [[nodiscard]] Lease acquire(std::size_t firstLoopScope);
  [[nodiscard]] bool empty() const noexcept;
  // Доступ к вершине требует наличия активного Lease
  CallFrame& top();
  [[nodiscard]] const CallFrame& top() const;
  void reset();

private:
  // Неактивные кадры сохраняют накопленную память до reset или уничтожения пула
  Array<UniquePtr<CallFrame>> frames;
  std::size_t activeCount = 0;
  void release() noexcept;
};

}

#endif //DATASTRUCTURES_CALL_FRAME_POOL_H
