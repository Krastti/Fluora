#ifndef DATASTRUCTURES_CALLFRAME_H
#define DATASTRUCTURES_CALLFRAME_H

#include "ds/array/Array.h"
#include "ds/dict/Dict.h"
#include "ast/localSlot.h"
#include "environment/value.h"

#include <cstddef>
#include <string>

namespace fluora {

// Хранит параметры, локальные имена и привязки global одного вызова функции
class CallFrame {
public:
  CallFrame() = default;

  CallFrame(const CallFrame&) = delete;
  CallFrame& operator=(const CallFrame&) = delete;

  // Inactive скрывает незанятую ячейку,
  // Global направляет поиск значения в общее окружение
  enum class BindingKind { Inactive, Local, Global };

  struct Binding {
    // Значение параметра или локального имени. При привязке global значение хранится в общей области
    Value value = 0.0;

    // Определяет, активно ли имя и где искать его значение
    BindingKind kind = BindingKind::Inactive;

    // Окружение проверяет этот признак перед изменением локального значения
    bool constant = false;
  };

  // Число областей циклов, открытых до входа в функцию. При поиске счётчика их пропускаем
  std::size_t firstLoopScope = 0;

  // Возвращает nullptr и для неизвестного имени, и для неактивной ячейки
  Binding* find(const std::string& name, std::size_t slot = ast::noLocalSlot);
  [[nodiscard]] const Binding* find(const std::string& name, std::size_t slot = ast::noLocalSlot) const;

  // Возвращает сохранённую ячейку имени или создаёт новую со стабильным адресом
  Binding& prepare(const std::string& name, std::size_t slot = ast::noLocalSlot);

  // Связывает слоты текущего вызова с ячейками кадра. При nullptr поиск идёт только по именам
  void useSlots(const Array<std::string>* names);

  // Освобождает значения вызова, сохраняя таблицу имён и ячейки для повторного использования
  void release() noexcept;

private:
  // HashTable сохраняет адреса ячеек при rehash. Записи живут до уничтожения кадра
  Dict<std::string, Binding> bindings;

  struct Slot {
    // Имя переменной
    std::string name;

    Binding* binding = nullptr;
  };

  // Кадр сохраняет имена и указатели на ячейки между вызовами без ссылок на AST
  Array<Slot> slots;

  // Только первые activeSlotCount слотов относятся к текущему вызову
  std::size_t activeSlotCount = 0;

  // Ищет ячейку даже до её активации. Слот подходит только при совпадении имени
  [[nodiscard]] const Binding* findBinding(const std::string& name, std::size_t slot) const;
};

}

#endif //DATASTRUCTURES_CALLFRAME_H
