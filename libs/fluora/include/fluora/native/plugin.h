#ifndef FLUORA_NATIVE_PLUGIN_H
#define FLUORA_NATIVE_PLUGIN_H

#include <stddef.h>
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

enum FluoraNativeType {
  FLUORA_NATIVE_NUMBER = 0,
  FLUORA_NATIVE_BOOL = 1,
  FLUORA_NATIVE_STRING = 2
};

typedef struct FluoraNativeString {
  const char* data;
  size_t size;
} FluoraNativeString;

typedef struct FluoraNativeValue {
  uint32_t type;
  double number;
  uint32_t boolean;
  FluoraNativeString string;
} FluoraNativeValue;

// Аргументы действуют до возврата callback, строки результата и ошибки — до следующего вызова
// Статус 0 означает успех; исключения не должны пересекать границу библиотеки
typedef int (FLUORA_NATIVE_CALL *FluoraNativeInvoke)(const FluoraNativeValue* arguments, size_t count,
                                                   FluoraNativeValue* result, FluoraNativeString* error);

typedef struct FluoraNativeFunction {
  const char* name;
  size_t arity;
  FluoraNativeInvoke invoke;
} FluoraNativeFunction;

typedef struct FluoraNativePlugin {
  uint32_t version;
  size_t size;
  size_t count;
  const FluoraNativeFunction* functions;
} FluoraNativePlugin;

// Библиотека экспортирует fluoraPluginInitV1; описатель живёт до выгрузки модуля
typedef const FluoraNativePlugin* (FLUORA_NATIVE_CALL *FluoraNativeInit)(void);

#ifdef __cplusplus
}
#endif

#endif // FLUORA_NATIVE_PLUGIN_H
