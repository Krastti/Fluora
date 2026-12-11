#include "fluora/native/storage/nativeResourceStore.h"
#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include <utility>
#include <limits>
namespace minilang {
NativeResourceStore::Record& NativeResourceStore::lookup(ResourceValue value, NativeCallContext& call) {
  const auto* found = records.find(value.resourceId);
  if (value.sessionId != call.session.id || !found || (*found)->module != &call.module) throw NativeError(4, "закрытый или чужой ресурс");
  return **found;
}
ResourceValue NativeResourceStore::create(std::string type, void* state, FluoraNativeDestroy destroy, NativeCallContext& call) {
  if (!NativePluginDescriptor::validName(type) || !destroy) throw NativeError(4, "неполный ресурс");
  if (records.size() >= call.session.values.limits.resources || nextResource == std::numeric_limits<uint64_t>::max()) throw NativeError(4, "предел ресурсов");
  UniquePtr<Record> record(new Record{&call.module, std::move(type), state, destroy, last, 0});
  const auto id = nextResource + 1;
  records.insert(id, std::move(record));
  if (last) records.at(last)->next = id;
  last = id; nextResource = id;
  return {call.session.id, id};
}
void* NativeResourceStore::get(ResourceValue value, const std::string& type, NativeCallContext& call) {
  auto& record = lookup(value, call);
  if (record.type != type) throw NativeError(4, "неверный тип ресурса");
  return record.state;
}
void NativeResourceStore::close(ResourceValue value, NativeCallContext& call) {
  auto& record = lookup(value, call);
  const bool ownsFrame = call.phase != NativePhase::Destroy;
  auto& cleanup = ownsFrame ? call.session.push(*record.module, NativePhase::Destroy) : call;
  const auto destroy = record.destroy;
  void* const state = record.state;
  const auto* host = call.session.host(*record.module);
  if (record.previous) records.at(record.previous)->next = record.next;
  if (record.next) records.at(record.next)->previous = record.previous;
  if (last == value.resourceId) last = record.previous;
  // Удаление записи инвалидирует все алиасы до внешнего обработчика
  records.remove(value.resourceId);
  FluoraNativeError error{};
  try {
    const auto status = destroy(state, host, call.session.id, cleanup.id, &error);
    if (status) throw NativeError(8, NativeError::copyMessage(error.message));
  } catch (...) { if (ownsFrame) call.session.pop(); throw; }
  if (ownsFrame) call.session.pop();
}
Array<std::string> NativeResourceStore::cleanup(NativeRunSession& session) {
  Array<std::string> errors;
  while (last) {
    const auto id = last;
    auto& call = session.push(*records.at(id)->module, NativePhase::Destroy);
    try {
      try { close({session.id, id}, call); }
      catch (const std::exception& e) { errors.push_back(e.what()); }
      catch (...) { errors.push_back("неизвестная ошибка destroy"); }
    } catch (...) {
      session.pop();
      throw;
    }
    session.pop();
  }
  return errors;
}
}
