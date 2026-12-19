#pragma once

#include <type_traits>
#include <utility>

namespace fluora {

template<typename Run>
auto CallFramePool::withFrame(const std::size_t firstLoopScope, Run&& run) {
  const auto depth = activeCount;
  auto& frame = acquire(firstLoopScope);
  try {
    if constexpr (std::is_void_v<decltype(std::forward<Run>(run)(frame))>) {
      std::forward<Run>(run)(frame);
      release();
    } else {
      auto result = std::forward<Run>(run)(frame);
      release();
      return result;
    }
  } catch (...) {
    // Перемещение результата может бросить исключение уже после возврата кадра в пул
    if (activeCount > depth) release();
    throw;
  }
}

}
