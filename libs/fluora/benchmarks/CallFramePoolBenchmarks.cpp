#include "BenchmarkSupport.h"
#include "runtime/callFramePool.h"

namespace fluora::bench {
namespace {
TEST(CallFrameBenchmarks, ColdPreparationAndRelease) {
  std::size_t count = 0;
  measure([&] {
    CallFrame frame;
    for (int i = 0; i < 64; ++i) {
      auto& binding = frame.prepare("name" + std::to_string(i));
      binding.kind = CallFrame::BindingKind::Local;
      binding.value = double(i);
    }
    count = std::get<double>(frame.find("name63")->value);
    frame.release();
  }, [&] { ASSERT_EQ(count, 63u); }, "prepare64BindingsAndRelease");
}

TEST(CallFrameBenchmarks, CachedPreparationAndLookup) {
  CallFrame frame;
  auto& binding = frame.prepare("x");
  binding.kind = CallFrame::BindingKind::Local;
  binding.value = 2.0;
  CallFrame::Binding* result = nullptr;
  measure([&] { result = &frame.prepare("x"); }, [&] { ASSERT_EQ(result, &binding); }, "prepareCachedBinding");
  measure([&] { result = frame.find("x"); }, [&] { ASSERT_EQ(result, &binding); }, "findMutableBinding");
  const auto& view = frame;
  const CallFrame::Binding* constResult = nullptr;
  measure([&] { constResult = view.find("x"); }, [&] { ASSERT_EQ(constResult, &binding); }, "findConstBinding");
  measure([&] { constResult = view.find("missing"); }, [&] { ASSERT_EQ(constResult, nullptr); }, "findMissingBinding");
  frame.release();
  measure([&] { constResult = view.find("x"); }, [&] { ASSERT_EQ(constResult, nullptr); }, "findReleasedBinding");
}

TEST(CallFramePoolBenchmarks, WarmFrameAndTop) {
  CallFramePool pool;
  pool.withFrame(2, [](CallFrame& frame) { frame.prepare("x"); });
  bool current = false;
  std::size_t first = 0;
  measure([&] {
    pool.withFrame(3, [&](CallFrame& frame) {
      current = &frame == &pool.top();
      first = std::as_const(pool).top().firstLoopScope;
      frame.prepare("x").kind = CallFrame::BindingKind::Global;
    });
  }, [&] {
    ASSERT_TRUE(pool.empty());
    ASSERT_EQ(first, 3u);
    ASSERT_TRUE(current);
    pool.withFrame(3, [](CallFrame& frame) { ASSERT_EQ(frame.find("x"), nullptr); });
  }, "acquireWarmFrameAndRelease");
}

TEST(CallFramePoolBenchmarks, ColdAcquireAndReset) {
  bool empty = false;
  measure([&] {
    CallFramePool pool;
    pool.withFrame(0, [](CallFrame& frame) { frame.prepare("x"); });
    pool.reset();
    empty = pool.empty();
  }, [&] { ASSERT_TRUE(empty); }, "acquireColdFrameAndReset");
}

TEST(CallFramePoolBenchmarks, DepthLimitAndActiveResetErrors) {
  CallFramePool pool;
  const auto recurse = [&](auto&& self, int remaining) -> void {
    pool.withFrame(0, [&](CallFrame&) {
      if (remaining > 1) self(self, remaining - 1);
    });
  };
  measureError([&] { recurse(recurse, 129); }, "глубина", "rejectDepthLimit");
  ASSERT_TRUE(pool.empty());
  pool.withFrame(0, [&](CallFrame&) {
    measureError<std::logic_error>([&] { pool.reset(); }, "во время вызова", "rejectResetDuringCall");
  });
}
}
}
