#ifndef DATASTRUCTURES_CALLFRAME_H
#define DATASTRUCTURES_CALLFRAME_H

#include "ds/array/Array.h"
#include "ds/dict/Dict.h"
#include "smart_pointers/UniquePtr.h"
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
  // Связывает имя с индексом ячейки в bindings даже после завершения вызова
  Dict<std::string, std::size_t> indices;

  // Кадр владеет ячейками. При росте массива их адреса сохраняются
  Array<UniquePtr<Binding>> bindings;

  struct Slot {
    // Проверяем имя, поскольку в другой функции тот же номер слота может обозначать другое имя
    std::string name;

    // Индекс ячейки в bindings для доступа без поиска в словаре
    std::size_t bindingIndex;
  };

  // Кадр сохраняет имена и индексы слотов между вызовами без ссылок на AST
  Array<Slot> slots;

  // Только первые activeSlotCount слотов относятся к текущему вызову
  std::size_t activeSlotCount = 0;

  // Используем слот только при совпадении имени, иначе ищем индекс в словаре
  [[nodiscard]] const std::size_t* findIndex(const std::string& name, std::size_t slot) const;
  std::size_t prepareIndex(const std::string& name);
};

}

#endif //DATASTRUCTURES_CALLFRAME_H
