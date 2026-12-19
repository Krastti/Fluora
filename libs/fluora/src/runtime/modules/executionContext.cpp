#include "runtime/modules/executionContext.h"
#include "ast/statements.h"

#include <utility>

namespace fluora {

ExecutionContext::ExecutionContext(std::istream& input, std::ostream& output)
  : input(input), output(output) {}

// Снимаем стек один раз, пока живы все кадры, включая повторные вызовы при рекурсии
void ExecutionContext::captureTrace(RuntimeDiagnostic& error, const void* node, SourcePosition position) const {
  if (error.trace.size()) return;
  for (const ExecutionFrame* frame = currentFrame; frame; frame = frame->caller) {
    TraceFrame entry;
    entry.function = frame->function ? frame->function->name : "<программа>";
    entry.position = position;
    if (sources && node) {
      if (const auto* path = sources->find(node)) entry.path = *path;
    }
    error.trace.push_back(std::move(entry));
    const auto* call = frame->caller ? frame->caller->activeExpression : nullptr;
    node = call;
    position = call ? call->position : SourcePosition{};
  }
}

}
