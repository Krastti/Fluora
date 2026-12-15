#ifndef DATASTRUCTURES_SOURCE_POSITION_H
#define DATASTRUCTURES_SOURCE_POSITION_H

#include <cstddef>

namespace fluora {

// Строка и столбец с единицы, смещение с нуля в байтах UTF-8. Строка 0 означает неизвестную позицию
struct SourcePosition {
  std::size_t line = 0;
  std::size_t column = 0;
  std::size_t byteOffset = 0;
};

}

#endif //DATASTRUCTURES_SOURCE_POSITION_H
