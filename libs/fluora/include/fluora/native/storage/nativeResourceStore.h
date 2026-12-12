#ifndef FLUORA_NATIVE_RESOURCE_STORE_H
#define FLUORA_NATIVE_RESOURCE_STORE_H
#include "fluora/native/execution/nativeCallContext.h"
#include "fluora/runtime/value.h"
namespace minilang {

// Хранит внешние ресурсы библиотек и вызывает их обработчики уничтожения при закрытии
class NativeResourceStore {

  // Карточка ресурса с состоянием, обработчиком уничтожения и связями с соседними записями
  struct Record {
    // Указывает на библиотеку ресурса для проверки доступа и вызова её обработчика
    const NativePluginDescriptor* module;

    // Хранит имя типа, чтобы не выдать состояние ресурса за объект другого типа
    std::string type;

    // Хранит указатель на состояние библиотеки, которое должен освободить обработчик destroy
    void* state;

    // Указывает на функцию библиотеки, освобождающую ресурс и его состояние
    FluoraNativeDestroy destroy;

    // Хранит ID предыдущего живого ресурса для закрытия в обратном порядке, 0 означает отсутствие
    FluoraResourceId previous = 0;

    // Хранит ID следующего живого ресурса для удаления записи из цепочки, 0 означает отсутствие
    FluoraResourceId next = 0;
  };

  // Владеет карточками ресурсов и позволяет находить их по ID
  Dict<FluoraResourceId, UniquePtr<Record>> records;

  // Хранит последний выданный ID, чтобы закрытый ресурс нельзя было спутать с новым
  FluoraResourceId nextResource = 0;

  // Указывает на последний живой ресурс, с которого начинается общая очистка
  FluoraResourceId last = 0;

  // Находит карточку и отклоняет закрытый ресурс или обращение из другой сессии либо библиотеки
  Record& lookup(ResourceValue value, NativeCallContext& call);
public:
  // Возвращает следующий номер для подготовки значения ресурса, не создавая запись и не занимая номер
  [[nodiscard]] uint64_t nextId() const { return nextResource + 1; }

  // Регистрирует ресурс и возвращает его идентификаторы; владение state переходит после успешной вставки
  ResourceValue create(std::string type, void* state, FluoraNativeDestroy destroy, NativeCallContext& call);

  // Проверяет доступ и ожидаемый тип, затем возвращает указатель на состояние без передачи владения
  void* get(ResourceValue value, const std::string& type, NativeCallContext& call);

  // Удаляет запись и вызывает destroy, делая все ссылки на ресурс недействительными даже при ошибке обработчика
  void close(ResourceValue value, NativeCallContext& call);

  // Закрывает оставшиеся ресурсы в обратном порядке создания и возвращает сообщения об ошибках обработчиков
  Array<std::string> cleanup(NativeRunSession& session);
};
}
#endif
