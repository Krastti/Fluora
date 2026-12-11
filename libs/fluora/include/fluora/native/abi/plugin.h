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

typedef int32_t FluoraNativeStatus;
typedef uint64_t FluoraSessionId;
typedef uint64_t FluoraCallId;
typedef uint64_t FluoraValueId;
typedef uint64_t FluoraResourceId;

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

enum FluoraNativeCapability {
  FLUORA_NATIVE_SCALARS = 1,
  FLUORA_NATIVE_ARRAYS = 2,
  FLUORA_NATIVE_STRUCTS = 4,
  FLUORA_NATIVE_RESOURCES = 8,
  FLUORA_NATIVE_CALLBACKS = 16,
  FLUORA_NATIVE_IO = 32
};

enum FluoraNativeKind {
  FLUORA_NATIVE_NUMBER = 0,
  FLUORA_NATIVE_BOOL = 1,
  FLUORA_NATIVE_STRING = 2,
  FLUORA_NATIVE_ARRAY = 3,
  FLUORA_NATIVE_STRUCT = 4,
  FLUORA_NATIVE_RESOURCE = 5
};

typedef struct FluoraBytes {
  const char* data;
  uint64_t size;
} FluoraBytes;

typedef struct FluoraNativeError {
  FluoraBytes message;
} FluoraNativeError;

typedef struct FluoraNativeLimits {
  uint32_t exports, nameBytes, arguments, fields;
  uint64_t stringBytes, arrayElements;
  uint32_t valueDepth, callDepth;
  uint64_t resources, values, contentBytes;
} FluoraNativeLimits;

typedef struct FluoraNativeHost FluoraNativeHost;
// Состояние принадлежит модулю; даже неуспешный start завершается через finish
// Все обработчики обязаны возвращать статус вместо исключения
typedef FluoraNativeStatus (FLUORA_NATIVE_CALL *FluoraNativeStart)(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*);
typedef FluoraNativeStatus (FLUORA_NATIVE_CALL *FluoraNativeFinish)(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*);
typedef FluoraNativeFinish FluoraNativeDestroy;
typedef FluoraNativeStatus (FLUORA_NATIVE_CALL *FluoraNativeInvoke)(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, const FluoraValueId*, uint32_t, FluoraValueId*, FluoraNativeError*);

// Байты выходов заимствуются до конца кадра, включая вложенные вызовы
// Для хранения между вызовами требуется retain либо собственная копия байтов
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

typedef struct FluoraNativeFunction {
  uint32_t size, arity;
  FluoraBytes name;
  FluoraNativeInvoke invoke;
} FluoraNativeFunction;

typedef struct FluoraNativePlugin {
  uint32_t version, size;
  uint64_t requiredCapabilities, optionalCapabilities;
  uint32_t functionCount, reserved;
  const FluoraNativeFunction* functions;
  FluoraNativeStart start;
  FluoraNativeFinish finish;
} FluoraNativePlugin;

// Описатель и его таблицы принадлежат модулю и живут до выгрузки
// Модуль экспортирует fluoraPluginInit с этой сигнатурой
typedef const FluoraNativePlugin* (FLUORA_NATIVE_CALL *FluoraNativeInit)(void);

#ifdef __cplusplus
}
#endif
#endif
