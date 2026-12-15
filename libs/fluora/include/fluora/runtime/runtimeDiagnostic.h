#ifndef DATASTRUCTURES_RUNTIME_DIAGNOSTIC_H
#define DATASTRUCTURES_RUNTIME_DIAGNOSTIC_H

#include "ds/array/Array.h"
#include "fluora/lexer/sourcePosition.h"

#include <string>
#include <utility>

namespace fluora {

struct TraceFrame {
  std::string function;
  std::string path;
  SourcePosition position;
};

struct RuntimeCause {
  std::string message;
  Array<TraceFrame> trace;
};

// Копии имён и путей живут дольше программы и кадров исполнителя
struct RuntimeDiagnostic {
  Array<TraceFrame> trace;
  Array<RuntimeCause> causes;

  // У ошибки из вложенного except уже могут быть более близкие причины
  void appendCause(const char* message, RuntimeDiagnostic& original) {
    causes.push_back(RuntimeCause{message, std::move(original.trace)});
    for (auto& cause : original.causes) causes.push_back(std::move(cause));
  }
};

}

#endif //DATASTRUCTURES_RUNTIME_DIAGNOSTIC_H
