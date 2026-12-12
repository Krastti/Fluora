#include "fluora/native/execution/nativeCallContext.h"
#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include <limits>
#include <utility>
namespace minilang {

namespace {
  uint64_t nextCall = 0;
}

NativeCallContext::NativeCallContext(
  NativeRunSession& session, const NativePluginDescriptor& module, const NativePhase phase)
  : session(session), module(module), phase(phase), id(0), parent(session.current() ? session.current()->id : 0) {

  std::lock_guard lock(
    NativeRunSession::gatewayMutex()
  );

  if (nextCall == std::numeric_limits<uint64_t>::max())
    throw NativeError(9, "исчерпаны токены вызовов");

  id = ++nextCall;
}

FluoraBytes NativeCallContext::message(std::string text) {
  messages.push_back(UniquePtr(new std::string(std::move(text))));

  const auto& value = *messages[messages.size() - 1];

  return {
    .data = value.data(),
    .size = value.size()
  };
}
}
