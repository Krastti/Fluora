#include "fluora/runtime/modules/executionContext.h"
#include "fluora/ast/statements.h"

#include <utility>

namespace fluora {

ExecutionContext::ExecutionContext(std::istream& input, std::ostream& output, RuntimeObserver* observer)
  : input(input), output(output), observer(observer) {}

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

void ExecutionContext::leaveFailedCall() const noexcept {
  if (!observer) return;
  try {
    observer->leaveCall(nullptr);
  } catch (...) {
    // Исключение из обработки узла уже передаётся вызывающему коду
  }
}

}
