#include "fluora/runtime/modules/executionContext.h"

namespace minilang {

ExecutionContext::ExecutionContext(std::istream& input, std::ostream& output, RuntimeObserver* observer)
  : input(input), output(output), observer(observer) {}

void ExecutionContext::leaveFailedCall() const noexcept {
  if (!observer) return;
  try {
    observer->leaveCall(nullptr);
  } catch (...) {
    // Исключение из обработки узла уже передаётся вызывающему коду
  }
}

}
