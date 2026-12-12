#ifndef FLUORA_NATIVE_PLUGIN_H
#define FLUORA_NATIVE_PLUGIN_H

#include <stdint.h>

#ifdef _WIN32
#define FLUORA_NATIVE_EXPORT __declspec(dllexport)
#define FLUORA_NATIVE_CALL __cdecl
#else
#define FLUORA_NATIVE_EXPORT __attribute__((visibility("default")))
#define FLUORA_NATIVE_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Код успеха или ошибки
typedef int32_t FluoraNativeStatus;

// Идентификатор сессии работы
typedef uint64_t FluoraSessionId;

/**
 * FluoraSessionId - номер сессии выполнения, по которому операции хоста находят
 * её окружение, хранилища значений и ресурсов, как по номеру заказа находят сам заказ
 * Fluora передаёт этот номер обработчикам библиотеки, а библиотека возвращает его
 * при обращении к хосту; завершённая сессия или обращение из чужого потока отклоняются
 */

// Идентификатор контекста конкретного вызова
typedef uint64_t FluoraCallId;

/**
 * FluoraCallId - номер текущего вызова обработчика внутри сессии, как номер
 * отдельной операции в заказе: start, invoke, finish и destroy получают свои номера
 * Библиотека передаёт его операциям хоста вместе с FluoraSessionId, чтобы хост проверил
 * активный кадр, определил модуль и фазу работы; после выхода временные значения кадра
 * освобождаются, а его номер больше не принимается, при вложенном вызове нужен его номер
 */

// Идентификатор значения, которым управляет Fluora
typedef uint64_t FluoraValueId;

/**
  FluoraValueId - это не самое значение, которое хранится.
  Если, например, есть число 3, которое хранится у интерпретатора,
  Библиотека при этом получает условный номер 123, по которому может
  запросить это число.

  Аналогия - номерок в гардеробе. Позволяет получить пальто, но не является им.
*/

// Имя типа идентификатора ресурса
typedef uint64_t FluoraResourceId;

// Коды результата
enum FluoraNativeStatusCode {
  FLUORA_NATIVE_OK = 0,
  FLUORA_NATIVE_LOAD = 1,
  FLUORA_NATIVE_COMPATIBILITY = 2,
  FLUORA_NATIVE_REGISTRATION = 3,
  FLUORA_NATIVE_ARGUMENT = 4,
  FLUORA_NATIVE_RESULT = 5,
  FLUORA_NATIVE_EXTERNAL = 6,
  FLUORA_NATIVE_CALLBACK = 7,
  FLUORA_NATIVE_CLEANUP = 8,
  FLUORA_NATIVE_CONTEXT = 9
};

// Поддерживаемые возможности
enum FluoraNativeCapability {
  FLUORA_NATIVE_SCALARS = 1,
  FLUORA_NATIVE_ARRAYS = 2,
  FLUORA_NATIVE_STRUCTS = 4,
  FLUORA_NATIVE_RESOURCES = 8,
  FLUORA_NATIVE_CALLBACKS = 16,
  FLUORA_NATIVE_IO = 32
};

// Виды значений
enum FluoraNativeKind {
  FLUORA_NATIVE_NUMBER = 0,
  FLUORA_NATIVE_BOOL = 1,
  FLUORA_NATIVE_STRING = 2,
  FLUORA_NATIVE_ARRAY = 3,
  FLUORA_NATIVE_STRUCT = 4,
  FLUORA_NATIVE_RESOURCE = 5
};

/**
 * Последовательность байтов
 * data - адрес начала байтов
 * size - количество байтов
*/
typedef struct FluoraBytes {
  const char* data;
  uint64_t size;
} FluoraBytes;

// Описание ошибки
typedef struct FluoraNativeError {
  FluoraBytes message;
} FluoraNativeError;

// Ограничения
typedef struct FluoraNativeLimits {
  uint32_t exports, nameBytes, arguments, fields;
  uint64_t stringBytes, arrayElements;
  uint32_t valueDepth, callDepth;
  uint64_t resources, values, contentBytes;
} FluoraNativeLimits;

typedef struct FluoraNativeHost FluoraNativeHost;
typedef FluoraNativeStatus (FLUORA_NATIVE_CALL *FluoraNativeStart)(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*);
typedef FluoraNativeStatus (FLUORA_NATIVE_CALL *FluoraNativeFinish)(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*);
typedef FluoraNativeFinish FluoraNativeDestroy;
typedef FluoraNativeStatus (FLUORA_NATIVE_CALL *FluoraNativeInvoke)(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, const FluoraValueId*, uint32_t, FluoraValueId*, FluoraNativeError*);

/**
 * Хост - таблица операций Fluora, адреса которых библиотека получает для работы
 * со значениями и окружением, например host->readNumber(session, call, value, &result, &error)
 * version - версия ABI, size - размер таблицы, capabilities - доступные возможности,
 * limits - ограничения операций
 *
 * valueKind - узнать вид значения
 * readNumber, readBool, readString - прочитать число, логическое значение или байты строки
 * makeNumber, makeBool, makeString - создать соответствующее значение и получить его ID
 *
 * arraySize - узнать длину массива
 * arrayGet - получить ID элемента по индексу
 * makeArray - создать массив из переданных ID значений
 *
 * structType - получить имя типа структуры
 * structFieldCount - узнать количество полей
 * structFieldName - получить имя поля по индексу
 * structGet - получить ID значения поля по имени
 * makeStruct - создать структуру по имени типа, именам полей и ID их значений
 *
 * retain - получить отдельный ID, удерживающий значение между вызовами
 * release - освободить значение, удержанное через retain
 *
 * resourceCreate - зарегистрировать ресурс с именем типа, состоянием и обработчиком уничтожения
 * resourceGet - получить указатель на состояние ресурса с проверкой ожидаемого типа
 * resourceClose - закрыть ресурс с вызовом обработчика уничтожения
 *
 * callFunction - вызвать функцию Fluora по имени с переданными ID аргументов
 * readLine - прочитать строку и отдельно сообщить о конце ввода через eof
 * writeBytes - записать байты в поток вывода Fluora
 */
struct FluoraNativeHost {
  uint32_t version, size;
  uint64_t capabilities;
  FluoraNativeLimits limits;
  FluoraNativeStatus (FLUORA_NATIVE_CALL *valueKind)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, uint32_t* kind, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *readNumber)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, double* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *readBool)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, uint32_t* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *readString)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraBytes* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *makeNumber)(FluoraSessionId session, FluoraCallId call, double value, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *makeBool)(FluoraSessionId session, FluoraCallId call, uint32_t value, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *makeString)(FluoraSessionId session, FluoraCallId call, FluoraBytes value, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *arraySize)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, uint64_t* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *arrayGet)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, uint64_t index, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *makeArray)(FluoraSessionId session, FluoraCallId call, const FluoraValueId* values, uint64_t count, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *structType)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraBytes* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *structFieldCount)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, uint32_t* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *structFieldName)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, uint32_t index, FluoraBytes* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *structGet)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraBytes name, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *makeStruct)(FluoraSessionId session, FluoraCallId call, FluoraBytes typeName, const FluoraBytes* names, const FluoraValueId* values, uint32_t count, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *retain)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *release)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *resourceCreate)(FluoraSessionId session, FluoraCallId call, FluoraBytes typeName, void* state, FluoraNativeDestroy destroy, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *resourceGet)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraBytes expectedType, void** result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *resourceClose)(FluoraSessionId session, FluoraCallId call, FluoraValueId value, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *callFunction)(FluoraSessionId session, FluoraCallId call, FluoraBytes name, const FluoraValueId* values, uint32_t count, FluoraValueId* result, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *readLine)(FluoraSessionId session, FluoraCallId call, FluoraValueId* result, uint32_t* eof, FluoraNativeError* error);
  FluoraNativeStatus (FLUORA_NATIVE_CALL *writeBytes)(FluoraSessionId session, FluoraCallId call, FluoraBytes value, FluoraNativeError* error);
};


/**
 * Описание одной экспортируемой функции
 * size - размер этой структуры
 * arity - количество аргументов
 * name - имя функции, под которым функцию увидит fluora
 * invoke - адрес обработчика, который нужно вызвать
 */
typedef struct FluoraNativeFunction {
  uint32_t size, arity;
  FluoraBytes name;
  FluoraNativeInvoke invoke;
} FluoraNativeFunction;

/**
 * Описание всей библиотеки.
 * version - версия ABI
 * size - размер описателя
 * requiredCapabilities - возможности, без которых библиотек не работает
 * optionalCapabilities - доп. возможности, которыми она может воспользоваться
 * functionCount - количество экспортируемых функций
 * start - адрес обработчика начала работы
 * finish - адрес обработчика завершения
 */
typedef struct FluoraNativePlugin {
  uint32_t version, size;
  uint64_t requiredCapabilities, optionalCapabilities;
  uint32_t functionCount, reserved;
  const FluoraNativeFunction* functions;
  FluoraNativeStart start;
  FluoraNativeFinish finish;
} FluoraNativePlugin;

typedef const FluoraNativePlugin* (FLUORA_NATIVE_CALL *FluoraNativeInit)(void); // NOLINT(*-redundant-void-arg)

#ifdef __cplusplus
}
#endif
#endif
