#include <gtest/gtest.h>

#include "support/AllocationFailure.h"
#include "runtime/callFramePool.h"
#include "environment/environment.h"

#include <cstddef>
#include <new>
#include <stdexcept>
#include <string>
#include <variant>

namespace {
struct CallFailed {};
}

TEST(CallFrame, SlotAndDictionaryKeepBindingAddressAcrossGrowth) {
  fluora::CallFrame frame;
  Array<std::string> names;
  names.push_back("first");
  frame.useSlots(&names);
  auto* binding = &frame.prepare("first", 0);
  binding->kind = fluora::CallFrame::BindingKind::Local;
  binding->value = 7.0;

  for (int i = 0; i < 256; ++i) frame.prepare("local" + std::to_string(i));

  ASSERT_EQ(frame.find("first", 0), binding);
  ASSERT_EQ(frame.find("first"), binding);
  ASSERT_EQ(frame.find("first", 256), binding);
  EXPECT_EQ(std::get<double>(binding->value), 7.0);
}

TEST(CallFramePool, FailedSlotSetupLeavesReusedFrameConsistent) {
  const std::string first(100, 'a');
  const std::string second(300, 'b');
  Array<std::string> names;
  names.push_back(first);
  Array<std::string> otherNames;
  otherNames.push_back(second);
  fluora::CallFramePool pool;
  const fluora::CallFrame::Binding* firstBinding = nullptr;
  pool.withFrame(0, [&](fluora::CallFrame& frame) {
    frame.useSlots(&names);
    firstBinding = &frame.prepare(first, 0);
    frame.prepare(second);
  });

  bool failed = false;
  {
    test::RejectAllocations guard;
    try {
      pool.withFrame(0, [&](fluora::CallFrame& frame) {
        frame.useSlots(&otherNames);
      });
    } catch (const std::bad_alloc&) {
      failed = true;
    }
  }
  EXPECT_TRUE(failed);
  EXPECT_TRUE(pool.empty());
  pool.withFrame(0, [&](fluora::CallFrame& frame) {
    frame.useSlots(&names);
    EXPECT_EQ(frame.find(first, 0), nullptr);
    EXPECT_EQ(&frame.prepare(first, 0), firstBinding);
    auto& secondBinding = frame.prepare(second, 0);
    secondBinding.kind = fluora::CallFrame::BindingKind::Local;
    EXPECT_EQ(frame.find(second, 0), &secondBinding);
  });
}

TEST(CallFramePool, ReusesFrameBindingsWithoutAllocationsAfterWarmup) {
  fluora::Environment environment;
  environment.assign("shared", 1.0);
  Array<std::string> parameters;
  parameters.push_back("parameter");
  Array<fluora::Value> arguments;
  arguments.push_back(7.0);
  const auto run = [&]() -> fluora::Value {
    environment.assign("local", 2.0);
    environment.declareConstant("fixed", 3.0);
    environment.bindGlobal("shared");
    return environment.lookup("parameter");
  };
  Array<std::string> slotNames;
  slotNames.push_back("parameter");
  environment.withFunctionScope(parameters, arguments, run);
  environment.withFunctionScope(parameters, arguments, &slotNames, run);
  bool failed = false;
  double result = 0;
  {
    test::RejectAllocations guard;
    try {
      for (int i = 0; i < 100; ++i) {
        result = std::get<double>(environment.withFunctionScope(parameters, arguments, run));
        result = std::get<double>(environment.withFunctionScope(parameters, arguments, &slotNames, run));
      }
    } catch (const std::bad_alloc&) {
      failed = true;
    }
  }
  EXPECT_FALSE(failed);
  EXPECT_EQ(result, 7.0);
}

TEST(CallFramePool, RecursiveCallsKeepIndependentValuesAndStableAddresses) {
  fluora::Environment environment;
  Array<std::string> parameters;
  parameters.push_back("n");
  const auto recurse = [&](auto&& self, int depth) -> fluora::Value {
    Array<fluora::Value> arguments;
    arguments.push_back(static_cast<double>(depth));
    return environment.withFunctionScope(parameters, arguments, [&]() -> fluora::Value {
      const auto* address = &environment.lookup("n");
      environment.assign("local", static_cast<double>(depth));
      double child = depth == 0 ? 0 : std::get<double>(self(self, depth - 1));
      EXPECT_EQ(&environment.lookup("n"), address);
      EXPECT_EQ(std::get<double>(*address), depth);
      EXPECT_EQ(std::get<double>(environment.lookup("local")), depth);
      return child + depth;
    });
  };
  EXPECT_EQ(std::get<double>(recurse(recurse, 20)), 210.0);
  EXPECT_THROW((void)environment.lookup("n"), std::invalid_argument);
}

TEST(CallFramePool, ExceptionReturnsAllFramesAndClearsBindings) {
  fluora::Environment environment;
  environment.assign("shared", 1.0);
  EXPECT_THROW(environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    environment.assign("outer", 2.0);
    return environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
      environment.bindGlobal("shared");
      environment.declareConstant("constant", 3.0);
      environment.withLoopVariable("counter", [&](fluora::Value&) { throw CallFailed{}; });
      return 0.0;
    });
  }), CallFailed);
  const auto verify = [&]() -> fluora::Value {
    EXPECT_THROW((void)environment.lookup("outer"), std::invalid_argument);
    EXPECT_THROW((void)environment.lookup("constant"), std::invalid_argument);
    EXPECT_THROW((void)environment.lookup("counter"), std::invalid_argument);
    environment.assign("constant", 4.0);
    environment.assign("shared", 5.0);
    return 0.0;
  };
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    verify();
    return environment.withFunctionScope({}, {}, verify);
  });
  EXPECT_EQ(std::get<double>(environment.lookup("shared")), 1.0);
}

TEST(CallFramePool, FailedArgumentCopyReturnsPartiallyInitializedFrame) {
  fluora::Environment environment;
  Array<std::string> parameters;
  parameters.push_back("first");
  parameters.push_back("second");
  Array<fluora::Value> arguments;
  arguments.push_back(1.0);
  arguments.push_back(std::string(200, 'x'));
  const auto run = []() -> fluora::Value { return 0.0; };
  environment.withFunctionScope(parameters, arguments, run);
  bool failed = false;
  {
    test::RejectAllocations guard;
    try {
      environment.withFunctionScope(parameters, arguments, run);
    } catch (const std::bad_alloc&) {
      failed = true;
    }
  }
  EXPECT_TRUE(failed);
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    EXPECT_THROW((void)environment.lookup("first"), std::invalid_argument);
    EXPECT_THROW((void)environment.lookup("second"), std::invalid_argument);
    return 0.0;
  });
  EXPECT_NO_THROW(environment.withFunctionScope(parameters, arguments, run));
}

TEST(CallFramePool, DepthLimitUnwindsAndAllowsNextCallAndReset) {
  fluora::Environment environment;
  const auto recurse = [&](auto&& self, int remaining) -> fluora::Value {
    return environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
      return remaining == 1 ? fluora::Value{1.0} : self(self, remaining - 1);
    });
  };
  EXPECT_EQ(std::get<double>(recurse(recurse, 128)), 1.0);
  EXPECT_THROW(recurse(recurse, 129), std::invalid_argument);
  EXPECT_EQ(std::get<double>(recurse(recurse, 2)), 1.0);
  EXPECT_NO_THROW(environment.reset());
}

TEST(CallFramePool, FailedNestedCallRestoresOuterFrame) {
  fluora::CallFramePool pool;
  pool.withFrame(2, [&](fluora::CallFrame& outer) {
    EXPECT_THROW(pool.withFrame(3, [](fluora::CallFrame&) { throw CallFailed{}; }), CallFailed);
    ASSERT_FALSE(pool.empty());
    EXPECT_EQ(&pool.top(), &outer);
    EXPECT_EQ(outer.firstLoopScope, 2u);
  });
  EXPECT_TRUE(pool.empty());
}

TEST(CallFramePool, ReleasesRetainedMemoryWhenDestroyed) {
  std::ptrdiff_t balance = 0;
  {
    test::TrackAllocations guard(balance);
    fluora::CallFramePool pool;
    pool.withFrame(0, [](fluora::CallFrame& frame) {
      auto& binding = frame.prepare("name exceeding small string storage");
      binding.value = std::string(200, 'x');
      binding.kind = fluora::CallFrame::BindingKind::Local;
    });
  }
  EXPECT_EQ(balance, 0);
}

TEST(CallFramePool, ReturnDestroysValuesWhileKeepingCachedCells) {
  fluora::CallFramePool pool;
  pool.withFrame(0, [](fluora::CallFrame& frame) { frame.prepare("value"); });
  std::ptrdiff_t balance = 0;
  {
    test::TrackAllocations guard(balance);
    pool.withFrame(0, [](fluora::CallFrame& frame) {
      auto& binding = frame.prepare("value");
      binding.value = std::string(200, 'x');
      binding.kind = fluora::CallFrame::BindingKind::Local;
    });
  }
  EXPECT_EQ(balance, 0);
}
