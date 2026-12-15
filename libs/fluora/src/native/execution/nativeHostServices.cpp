#include "fluora/native/execution/nativeHostServices.h"
#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/structFactory.h"
#include "fluora/ast/expressions.h"
#include <istream>
#include <ostream>
#include <utility>
namespace fluora {
namespace {
std::string bytes(FluoraBytes value, uint64_t limit) {
  if (value.size > limit || (!value.data && value.size)) throw NativeError(4, "неверная длина байтов");
  return value.size ? std::string(value.data, static_cast<std::size_t>(value.size)) : std::string{};
}
void sequence(const void* values, uint64_t count, uint64_t limit) {
  if (count > limit || (!values && count)) throw NativeError(4, "неверная длина последовательности");
}
template<typename T> const T& require(const Value& value) {
  const auto* found = std::get_if<T>(&value);
  if (!found) throw NativeError(4, "неверный вид значения");
  return *found;
}
uint32_t kindOf(const Value& value) {
  if (std::holds_alternative<double>(value)) return 0;
  if (std::holds_alternative<bool>(value)) return 1;
  if (std::holds_alternative<std::string>(value)) return 2;
  if (std::holds_alternative<ArrayValue>(value)) return 3;
  if (std::holds_alternative<StructValue>(value)) return 4;
  if (std::holds_alternative<ResourceValue>(value)) return 5;
  throw NativeError(4, "служебное значение");
}
const Array<std::string>& fields(NativeCallContext& frame, const Value& value) {
  const auto& object = require<StructValue>(value).get();
  const auto* declaration = frame.session.context.structures.find(object.typeName);
  if (!declaration) throw NativeError(4, "тип структуры недоступен");
  return (**declaration).fields;
}
Value callback(NativeCallContext& frame, const std::string& name, const Array<Value>& args) {
  auto& context = frame.session.context;
  const auto* found = context.functions.find(name);
  if (!found || (**found).parameters.size() != args.size()) throw NativeError(7, "неизвестная функция или арность: " + name);
  ast::Call node(name, {});
  if (context.observer) context.observer->enterExpression(node);
  try {
    auto result = context.executeFunction(**found, args);
    if (!result.has_value()) throw NativeError(7, "функция не вернула значение");
    Value value = std::move(result.value());
    if (context.observer) context.observer->leaveCall(&value);
    return value;
  } catch (const std::exception& e) { context.leaveFailedCall(); throw NativeError(7, name + ": " + e.what()); }
  catch (...) { context.leaveFailedCall(); throw NativeError(7, name + ": неизвестная ошибка"); }
}
// Статическое сообщение используется и при устаревшем токене: старый кадр не разыменовывается
template<typename Operation>
FluoraNativeStatus protect(FluoraSessionId sessionId, FluoraCallId callId, FluoraNativeError* error, uint64_t capability, bool creation, bool runtimeOnly, Operation operation) noexcept {
  if (error) *error = {};
  NativeCallContext* frame = nullptr;
  try {
    std::unique_lock lock(NativeRunSession::gatewayMutex());
    auto& session = NativeRunSession::lookup(sessionId);
    frame = &session.call(callId);
    // Только поток-владелец получает ссылку; чужой поток отклоняется под блокировкой
    // Не держим шлюз во время callback, который может ожидать свой рабочий поток
    lock.unlock();
    if (!(frame->module.capabilities & capability)) throw NativeError(2, "возможность не согласована");
    const bool closing = frame->phase == NativePhase::Finish || frame->phase == NativePhase::Destroy;
    if ((creation && closing) || (runtimeOnly && frame->phase != NativePhase::Invoke)) throw NativeError(9, "операция запрещена в этой фазе");
    operation(session, *frame);
    return 0;
  } catch (const std::exception& e) {
    const auto* native = dynamic_cast<const NativeError*>(&e);
    if (error) {
      static const char fallback[] = "native host operation failed";
      error->message = {fallback, sizeof(fallback) - 1};
      if (frame) { try { error->message = frame->message(e.what()); } catch (...) {} }
    }
    return native ? native->category : FLUORA_NATIVE_EXTERNAL;
  } catch (...) {
    static const char fallback[] = "unknown native host error";
    if (error) error->message = {fallback, sizeof(fallback) - 1};
    return FLUORA_NATIVE_EXTERNAL;
  }
}
FluoraNativeStatus FLUORA_NATIVE_CALL valueKind(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, uint32_t* kind, FluoraNativeError* error) {
  if (kind) *kind = {};
  return protect(sessionId, callId, error, 1, false, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!kind) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *kind = kindOf(valueOf(value));
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL readNumber(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, double* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, false, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = require<double>(valueOf(value));
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL readBool(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, uint32_t* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, false, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = require<bool>(valueOf(value)) ? 1 : 0;
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL readString(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraBytes* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, false, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = frame.message(require<std::string>(valueOf(value)));
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL makeNumber(FluoraSessionId sessionId, FluoraCallId callId, double value, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = store.add(Value{value}, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL makeBool(FluoraSessionId sessionId, FluoraCallId callId, uint32_t value, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    if (value > 1) throw NativeError(4, "bool должен быть 0/1"); *result = store.add(Value{value != 0}, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL makeString(FluoraSessionId sessionId, FluoraCallId callId, FluoraBytes value, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = store.add(Value{bytes(value, store.limits.stringBytes)}, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL arraySize(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, uint64_t* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 2, false, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = require<ArrayValue>(valueOf(value)).elements.size();
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL arrayGet(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, uint64_t index, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 2, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    const auto& array = require<ArrayValue>(valueOf(value)); if (index >= array.elements.size()) throw NativeError(4, "индекс вне массива"); *result = store.add(elementValue(array.elements[index]), frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL makeArray(FluoraSessionId sessionId, FluoraCallId callId, const FluoraValueId* values, uint64_t count, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 2, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    sequence(values, count, store.limits.arrayElements); uint64_t budget = 0; for (uint64_t i = 0; i < count; ++i) {
      const auto& item = valueOf(values[i]);
      if (kindOf(item) > 2) throw NativeError(4, "массив требует скаляр");
      const auto amount = store.measure(item) + sizeof(FluoraValueId);
      if (amount > store.limits.contentBytes || budget > store.limits.contentBytes - amount) throw NativeError(4, "предел массива");
      budget += amount;
    }
    ArrayValue array; for (uint64_t i = 0; i < count; ++i) array.elements.push_back(scalarElement(valueOf(values[i]))); *result = store.add(Value{std::move(array)}, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL structType(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraBytes* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 4, false, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = frame.message(require<StructValue>(valueOf(value)).get().typeName);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL structFieldCount(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, uint32_t* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 4, false, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = static_cast<uint32_t>(fields(frame, valueOf(value)).size());
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL structFieldName(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, uint32_t index, FluoraBytes* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 4, false, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    const auto& names = fields(frame, valueOf(value)); if (index >= names.size()) throw NativeError(4, "индекс вне полей"); *result = frame.message(names[index]);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL structGet(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraBytes name, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 4, true, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    const auto& object = require<StructValue>(valueOf(value)).get(); const auto* field = object.fields.find(bytes(name, store.limits.nameBytes)); if (!field) throw NativeError(4, "неизвестное поле"); *result = store.add(*field, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL makeStruct(FluoraSessionId sessionId, FluoraCallId callId, FluoraBytes typeName, const FluoraBytes* names, const FluoraValueId* values, uint32_t count, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 4, true, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    sequence(names, count, store.limits.fields); sequence(values, count, store.limits.fields); Array<std::string> keys; Array<Value> args; for (uint32_t i = 0; i < count; ++i) { keys.push_back(bytes(names[i], store.limits.nameBytes)); args.push_back(valueOf(values[i])); } *result = store.add(StructFactory::named(session.context, bytes(typeName, store.limits.nameBytes), keys, args), frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL retain(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 1, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = store.retain(value, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL release(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraNativeError* error) {

  return protect(sessionId, callId, error, 1, false, false, [&](NativeRunSession& session, NativeCallContext& frame) {

    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    store.release(value, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL resourceCreate(FluoraSessionId sessionId, FluoraCallId callId, FluoraBytes typeName, void* state, FluoraNativeDestroy destroy, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 8, true, false, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    const auto type = bytes(typeName, store.limits.nameBytes); const auto candidate = store.add(Value{ResourceValue{session.id, session.resources.nextId()}}, frame); (void)session.resources.create(type, state, destroy, frame); *result = candidate;
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL resourceGet(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraBytes expectedType, void** result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 8, false, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    *result = session.resources.get(require<ResourceValue>(valueOf(value)), bytes(expectedType, store.limits.nameBytes), frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL resourceClose(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId value, FluoraNativeError* error) {

  return protect(sessionId, callId, error, 8, false, true, [&](NativeRunSession& session, NativeCallContext& frame) {

    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    session.resources.close(require<ResourceValue>(valueOf(value)), frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL callFunction(FluoraSessionId sessionId, FluoraCallId callId, FluoraBytes name, const FluoraValueId* values, uint32_t count, FluoraValueId* result, FluoraNativeError* error) {
  if (result) *result = {};
  return protect(sessionId, callId, error, 16, true, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    sequence(values, count, store.limits.arguments); Array<Value> args; for (uint32_t i = 0; i < count; ++i) { args.push_back(valueOf(values[i])); rejectArray(args[i]); } *result = store.add(callback(frame, bytes(name, store.limits.nameBytes), args), frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL readLine(FluoraSessionId sessionId, FluoraCallId callId, FluoraValueId* result, uint32_t* eof, FluoraNativeError* error) {
  if (result) *result = {}; if (eof) *eof = {};
  return protect(sessionId, callId, error, 32, true, true, [&](NativeRunSession& session, NativeCallContext& frame) {
    if (!result) throw NativeError(4, "пустой выход"); if (!eof) throw NativeError(4, "пустой выход");
    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    if (!session.context.nativeInputAvailable) throw NativeError(6, "поток ввода отсутствует");
    std::string line;
    bool newline = false;
    char character;
    while (session.context.input.get(character)) {
      if (character == '\n') { newline = true; break; }
      if (line.size() >= store.limits.stringBytes) throw NativeError(4, "предел строки ввода");
      line.push_back(character);
    }
    if (session.context.input.bad() || (session.context.input.fail() && !session.context.input.eof())) throw NativeError(6, "ошибка ввода");
    if (newline && !line.empty() && line.back() == '\r') line.pop_back();
    *eof = !newline && line.empty() && session.context.input.eof() ? 1 : 0;
    *result = store.add(Value{std::move(line)}, frame);
  });
}
FluoraNativeStatus FLUORA_NATIVE_CALL writeBytes(FluoraSessionId sessionId, FluoraCallId callId, FluoraBytes value, FluoraNativeError* error) {

  return protect(sessionId, callId, error, 32, false, true, [&](NativeRunSession& session, NativeCallContext& frame) {

    auto& store = session.values;
    [[maybe_unused]] const auto valueOf = [&](FluoraValueId id) -> const Value& { return store.get(id, frame); };
    const auto text = bytes(value, store.limits.stringBytes); session.context.output.write(text.data(), static_cast<std::streamsize>(text.size())); if (!session.context.output) throw NativeError(6, "ошибка вывода");
  });
}
}
const FluoraNativeHost* NativeHostServices::table(uint64_t capabilities) {
  static const auto tables = [] {
    Array<FluoraNativeHost> result;
    for (uint64_t mask = 0; mask < 64; ++mask) {
      FluoraNativeHost host{};
      host.version = 2; host.size = sizeof(host); host.capabilities = mask;
      host.limits = NativeRunSession::defaultLimits();
      host.valueKind = &valueKind;
      host.readNumber = &readNumber;
      host.readBool = &readBool;
      host.readString = &readString;
      host.makeNumber = &makeNumber;
      host.makeBool = &makeBool;
      host.makeString = &makeString;
      host.arraySize = &arraySize;
      host.arrayGet = &arrayGet;
      host.makeArray = &makeArray;
      host.structType = &structType;
      host.structFieldCount = &structFieldCount;
      host.structFieldName = &structFieldName;
      host.structGet = &structGet;
      host.makeStruct = &makeStruct;
      host.retain = &retain;
      host.release = &release;
      host.resourceCreate = &resourceCreate;
      host.resourceGet = &resourceGet;
      host.resourceClose = &resourceClose;
      host.callFunction = &callFunction;
      host.readLine = &readLine;
      host.writeBytes = &writeBytes;
      result.push_back(host);
    }
    return result;
  }();
  return &tables[capabilities & 63];
}
}
