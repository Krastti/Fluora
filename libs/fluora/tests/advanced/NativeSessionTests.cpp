#include <gtest/gtest.h>
#include "NativeSupport.h"
#include <thread>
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
