#include <gtest/gtest.h>
#include "NativeSupport.h"
#include <thread>
#include <exception>
#include <new>
#include <cstddef>
#include "support/AllocationFailure.h"
using namespace nativeTest;
namespace {
std::string events;
FluoraNativeStatus FLUORA_NATIVE_CALL destroy(void*,const FluoraNativeHost*,FluoraSessionId,FluoraCallId,FluoraNativeError*) { events += "D"; return 0; }
FluoraNativeStatus FLUORA_NATIVE_CALL init(const FluoraNativeHost* h,FluoraSessionId s,FluoraCallId c,void** state,FluoraNativeError* e) { events += "S"; *state = &events; FluoraValueId value{}; return h->resourceCreate(s,c,bytes("Handle"),nullptr,destroy,&value,e); }
FluoraNativeStatus FLUORA_NATIVE_CALL badInit(const FluoraNativeHost* h,FluoraSessionId s,FluoraCallId c,void** state,FluoraNativeError* e) { init(h,s,c,state,e); return 6; }
FluoraNativeStatus FLUORA_NATIVE_CALL done(void* state,const FluoraNativeHost*,FluoraSessionId,FluoraCallId,FluoraNativeError*) { if (state == &events) events += "F"; return 0; }
}
TEST(NativeSessionTests, CleansResourcesBeforeFinishIncludingPartialStartAndNextRun) {
  auto p = plugin(); p.start = init; p.finish = done; NativePluginDescriptor module(&p,"module"); NativeFunctionRegistry registry; add(registry,module);
  events.clear(); EXPECT_EQ(run("print 1",registry),"1.0\n"); EXPECT_EQ(events,"SDF");
  p.start = badInit; events.clear(); EXPECT_THROW(run("print 1",registry),NativeError); EXPECT_EQ(events,"SDF");
  p.start = init; events.clear(); EXPECT_EQ(run("print 2",registry),"2.0\n"); EXPECT_EQ(events,"SDF");
}
TEST(NativeSessionTests, RejectsStaleCallSessionAndWrongThread) {
  FluoraSessionId session; FluoraCallId call; const auto* host = NativeHostServices::table(63);
  { Harness h; session = h.session.id; call = h.frame->id;
    FluoraNativeStatus status = 0;
    std::thread worker([&] { FluoraValueId result{}; FluoraNativeError error{}; status = host->makeNumber(session,call,1,&result,&error); }); worker.join(); EXPECT_EQ(status,9);
    auto& inner = h.session.push(h.module,NativePhase::Invoke); auto stale = inner.id; h.session.pop();
    FluoraValueId result{}; FluoraNativeError error{}; EXPECT_EQ(host->makeNumber(session,stale,1,&result,&error),9);
  }
  FluoraValueId result{}; FluoraNativeError error{}; EXPECT_EQ(host->makeNumber(session,call,1,&result,&error),9);
}

TEST(NativeSessionTests, ReleasesRegistryAfterLastSessionAndPreservesOuterSession) {
  std::istringstream input;
  std::ostringstream output;
  ExecutionContext context(input, output, nullptr);
  std::ptrdiff_t balance = 0;
  {
    test::TrackAllocations guard(balance);
    NativeRunSession outer(context);
    {
      NativeRunSession inner(context);
      EXPECT_EQ(&NativeRunSession::lookup(inner.id), &inner);
    }
    EXPECT_EQ(&NativeRunSession::lookup(outer.id), &outer);
  }
  EXPECT_EQ(balance, 0);
}

namespace {
UniquePtr<test::RejectAllocations> rejectedAllocations;
FluoraValueId failedArgument = 0;
int finishCalls = 0;

FluoraNativeStatus FLUORA_NATIVE_CALL failInvocation(
  void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId,
  const FluoraValueId* arguments, uint32_t, FluoraValueId*, FluoraNativeError*) {
  failedArgument = arguments[0];
  rejectedAllocations.reset(new test::RejectAllocations);
  throw std::exception{};
}

FluoraNativeStatus FLUORA_NATIVE_CALL failDestroy(
  void* state, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) {
  ++*static_cast<int*>(state);
  rejectedAllocations.reset(new test::RejectAllocations);
  throw std::exception{};
}

FluoraNativeStatus FLUORA_NATIVE_CALL countDestroy(
  void* state, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) {
  ++*static_cast<int*>(state);
  return FLUORA_NATIVE_OK;
}

FluoraNativeStatus FLUORA_NATIVE_CALL failFinish(
  void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) {
  ++finishCalls;
  rejectedAllocations.reset(new test::RejectAllocations);
  throw std::exception{};
}

FluoraNativeStatus FLUORA_NATIVE_CALL countFinish(
  void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) {
  ++finishCalls;
  return FLUORA_NATIVE_OK;
}
}

TEST(NativeSessionTests, RestoresOuterFrameWhenInvocationDiagnosticAllocationFails) {
  Harness h;
  FluoraNativeFunction function{sizeof(FluoraNativeFunction), 1, bytes("failure"), failInvocation};
  Array<Value> arguments;
  arguments.push_back(42.0);
  bool failed = false;
  try {
    h.session.invoke(h.module, function, arguments);
  } catch (const std::bad_alloc&) {
    failed = true;
  }
  rejectedAllocations.reset();

  EXPECT_TRUE(failed);
  EXPECT_EQ(h.session.current(), h.frame);
  EXPECT_THROW(h.session.values.get(failedArgument, *h.frame), NativeError);
  // Освобождённое временное значение больше не занимает лимит хранилища
  h.session.values.limits.values = 1;
  EXPECT_NO_THROW(h.session.values.add(7.0, *h.frame));
}

TEST(NativeSessionTests, RetriesCleanupAfterResourceFrameAllocationFails) {
  int destroyCalls = 0;
  Harness h;
  h.session.resources.create("Handle", &destroyCalls, countDestroy, *h.frame);
  bool failed = false;
  {
    test::RejectAllocations guard;
    try {
      h.session.finish();
    } catch (const std::bad_alloc&) {
      failed = true;
    }
  }
  EXPECT_TRUE(failed);
  EXPECT_EQ(destroyCalls, 0);
  EXPECT_EQ(h.session.current(), h.frame);
  EXPECT_EQ(h.session.finish().size(), 0);
  EXPECT_EQ(destroyCalls, 1);
  EXPECT_EQ(h.session.finish().size(), 0);
  EXPECT_EQ(destroyCalls, 1);
}

TEST(NativeSessionTests, ResumesResourceCleanupWithoutRepeatingFailedDestroy) {
  int firstCalls = 0;
  int lastCalls = 0;
  Harness h;
  h.session.resources.create("Handle", &firstCalls, countDestroy, *h.frame);
  h.session.resources.create("Handle", &lastCalls, failDestroy, *h.frame);
  bool failed = false;
  try {
    h.session.finish();
  } catch (const std::bad_alloc&) {
    failed = true;
  }
  rejectedAllocations.reset();

  EXPECT_TRUE(failed);
  EXPECT_EQ(h.session.current(), h.frame);
  EXPECT_EQ(lastCalls, 1);
  EXPECT_EQ(firstCalls, 0);
  EXPECT_EQ(h.session.finish().size(), 0);
  EXPECT_EQ(firstCalls, 1);
  EXPECT_EQ(lastCalls, 1);
}

TEST(NativeSessionTests, ResumesModuleCleanupWithoutRepeatingFailedFinish) {
  Harness h;
  finishCalls = 0;
  h.description.finish = countFinish;
  auto description = plugin();
  description.finish = failFinish;
  NativePluginDescriptor module(&description, "second.module");
  Array<const NativePluginDescriptor*> modules;
  modules.push_back(&module);
  h.session.start(modules);
  bool failed = false;
  try {
    h.session.finish();
  } catch (const std::bad_alloc&) {
    failed = true;
  }
  rejectedAllocations.reset();

  EXPECT_TRUE(failed);
  EXPECT_EQ(h.session.current(), h.frame);
  EXPECT_EQ(finishCalls, 1);
  EXPECT_EQ(h.session.finish().size(), 0);
  EXPECT_EQ(finishCalls, 2);
  EXPECT_EQ(h.session.finish().size(), 0);
  EXPECT_EQ(finishCalls, 2);
}

namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL reportFinishError(void*, const FluoraNativeHost*, FluoraSessionId,
                                                FluoraCallId, FluoraNativeError*) {
  return 6;
}
}

TEST(NativeSessionTests, PreservesPrimaryTraceWhenCleanupFails) {
  auto description = plugin();
  description.finish = reportFinishError;
  NativePluginDescriptor module(&description, "module");
  NativeFunctionRegistry registry;
  add(registry, module);
  try {
    run("function f():\nthrow \"primary\"\nend\ntry\nthrow \"original\"\nexcept\nf()\nend", registry);
    FAIL();
  } catch (const NativeError& error) {
    EXPECT_NE(std::string(error.what()).find("primary"), std::string::npos);
    EXPECT_EQ(error.secondaryErrors.size(), 1u);
    ASSERT_EQ(error.trace.size(), 2u);
    EXPECT_EQ(error.trace[0].function, "f");
    EXPECT_EQ(error.trace[0].position.line, 2u);
    ASSERT_EQ(error.causes.size(), 1u);
    EXPECT_EQ(error.causes[0].message, "original");
    ASSERT_EQ(error.causes[0].trace.size(), 1u);
    EXPECT_EQ(error.causes[0].trace[0].position.line, 5u);
  }
}
