#ifndef DATASTRUCTURES_CALL_FRAME_POOL_H
#define DATASTRUCTURES_CALL_FRAME_POOL_H

#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include "runtime/callFrame.h"

#include <cstddef>

namespace fluora {

// Активные кадры образуют стек. Следующий вызов на той же глубине использует освободившийся кадр
class CallFramePool {
private:
  // Пул владеет кадрами до reset или уничтожения. При росте массива адреса кадров сохраняются
  Array<UniquePtr<CallFrame>> frames;

  // Первые activeCount кадров заняты, остальные доступны для повторного использования
  std::size_t activeCount = 0;

  CallFrame& acquire(std::size_t firstLoopScope);
  void release() noexcept;

public:
  CallFramePool() = default;
  CallFramePool(const CallFramePool&) = delete;
  CallFramePool& operator=(const CallFramePool&) = delete;

  // Ссылка на кадр действует только внутри run. При выходе из run кадр возвращается в пул
  template<typename Run>
  auto withFrame(std::size_t firstLoopScope, Run&& run);

  [[nodiscard]] bool empty() const noexcept;

  // Доступ к вершине требует наличия активного вызова
  CallFrame& top();
  [[nodiscard]] const CallFrame& top() const;
  // Освобождает все кадры только после завершения активных вызовов
  void reset();
};

}

#include "runtime/callFramePool.tpp"

#endif //DATASTRUCTURES_CALL_FRAME_POOL_H
