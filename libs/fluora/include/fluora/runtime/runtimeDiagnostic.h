#ifndef DATASTRUCTURES_RUNTIME_DIAGNOSTIC_H
#define DATASTRUCTURES_RUNTIME_DIAGNOSTIC_H

#include "ds/array/Array.h"
#include "fluora/lexer/sourcePosition.h"

#include <string>

namespace fluora {

struct TraceFrame {
  std::string function;
  std::string path;
  SourcePosition position;
};

// Копии имён и путей живут дольше программы и кадров исполнителя
struct RuntimeDiagnostic {
  Array<TraceFrame> trace;
};

}

#endif //DATASTRUCTURES_RUNTIME_DIAGNOSTIC_H
