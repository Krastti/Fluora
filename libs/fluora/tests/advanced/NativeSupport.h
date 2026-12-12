#ifndef FLUORA_NATIVE_TEST_SUPPORT_H
#define FLUORA_NATIVE_TEST_SUPPORT_H
#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/execution/nativeHostServices.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/native/functions/pluginFunction.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/interpreter.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include <sstream>
#include <utility>
namespace nativeTest {
using namespace minilang;
inline FluoraBytes bytes(const char* text) { return {text, std::char_traits<char>::length(text)}; }
inline FluoraNativeStatus FLUORA_NATIVE_CALL start(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*) { return 0; }
inline FluoraNativeStatus FLUORA_NATIVE_CALL finish(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) { return 0; }
inline FluoraNativeStatus FLUORA_NATIVE_CALL echo(void*, const FluoraNativeHost* host, FluoraSessionId session, FluoraCallId call, const FluoraValueId* args, uint32_t count, FluoraValueId* result, FluoraNativeError* error) {
  return count == 1 ? host->retain(session, call, args[0], result, error) : FLUORA_NATIVE_ARGUMENT;
}
inline FluoraNativePlugin plugin(uint64_t capabilities = 63) {
  return {2, sizeof(FluoraNativePlugin), 1, capabilities & ~uint64_t{1}, 0, 0, nullptr, start, finish};
}
inline void add(NativeFunctionRegistry& registry, const NativePluginDescriptor& module) {
  Array<UniquePtr<NativeFunction>> functions;
  for (uint32_t i = 0; i < module.plugin->functionCount; ++i) functions.push_back(UniquePtr<NativeFunction>(new PluginFunction(module, module.plugin->functions[i])));
  registry.addPackage(std::move(functions), &module);
}
struct Harness {
  std::istringstream input;
  std::ostringstream output;
  ExecutionContext context{input, output, nullptr};
  FluoraNativePlugin description = plugin();
  NativePluginDescriptor module{&description, "test.module"};
  NativeRunSession session{context};
  NativeCallContext* frame;
  const FluoraNativeHost* host;
  Harness() {
    context.nativeSession = &session;
    Array<const NativePluginDescriptor*> modules; modules.push_back(&module); session.start(modules);
    frame = &session.push(module, NativePhase::Invoke); host = session.host(module);
  }
  ~Harness() { session.pop(); }
};
inline std::string run(const std::string& source, const NativeFunctionRegistry& registry, RuntimeObserver* observer = nullptr) {
  auto statements = Parser::parse(Lexer::tokenize(source));
  std::ostringstream output;
  Interpreter::execute(statements, output, registry, observer);
  return output.str();
}
}
#endif
