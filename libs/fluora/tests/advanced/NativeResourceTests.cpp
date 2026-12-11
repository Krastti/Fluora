#include <gtest/gtest.h>
#include "NativeSupport.h"
using namespace nativeTest;
namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL destroy(void* state,const FluoraNativeHost*,FluoraSessionId,FluoraCallId,FluoraNativeError*) { ++*static_cast<int*>(state); return 0; }
FluoraNativeStatus FLUORA_NATIVE_CALL badDestroy(void* state,const FluoraNativeHost* h,FluoraSessionId s,FluoraCallId c,FluoraNativeError* e) { destroy(state,h,s,c,e); return FLUORA_NATIVE_EXTERNAL; }
}
TEST(NativeResourceTests, AliasesCloseExactlyOnceAndRejectForeignTypeOrSession) {
  int count = 0; Harness h;
  auto resource = h.session.resources.create("Handle",&count,destroy,*h.frame);
  auto alias = resource;
  EXPECT_EQ(h.session.resources.get(alias,"Handle",*h.frame),&count);
  EXPECT_THROW(h.session.resources.get(alias,"Other",*h.frame),NativeError);
  auto foreign = alias; ++foreign.sessionId;
  EXPECT_THROW(h.session.resources.get(foreign,"Handle",*h.frame),NativeError);
  h.session.resources.close(resource,*h.frame);
  EXPECT_THROW(h.session.resources.close(alias,*h.frame),NativeError);
  EXPECT_EQ(count,1);
}
TEST(NativeResourceTests, FailedCreateKeepsOwnershipAndDestroyErrorDoesNotRepeat) {
  int count = 0;
  { Harness h;
    EXPECT_THROW(h.session.resources.create("Handle",&count,nullptr,*h.frame),NativeError);
    auto resource = h.session.resources.create("Handle",&count,badDestroy,*h.frame);
    EXPECT_THROW(h.session.resources.close(resource,*h.frame),NativeError);
    EXPECT_THROW(h.session.resources.get(resource,"Handle",*h.frame),NativeError);
  }
  EXPECT_EQ(count,1);
}
TEST(NativeResourceTests, HostCreateFailureDoesNotAcquireState) {
  Harness h; int count = 0; h.session.values.limits.values = 0;
  FluoraValueId value = 99; FluoraNativeError error{};
  EXPECT_NE(h.host->resourceCreate(h.session.id,h.frame->id,bytes("Handle"),&count,destroy,&value,&error),0);
  EXPECT_EQ(value,0u); EXPECT_EQ(count,0);
}
namespace {
std::string closeOrder;
FluoraNativeStatus FLUORA_NATIVE_CALL orderedDestroy(void* state,const FluoraNativeHost*,FluoraSessionId,FluoraCallId,FluoraNativeError*) { closeOrder += *static_cast<char*>(state); return 0; }
}
TEST(NativeResourceTests, CleanupUsesReverseOrderAndRejectsOtherModule) {
  char first = 'A', second = 'B'; closeOrder.clear();
  { Harness h;
    auto resource = h.session.resources.create("Handle",&first,orderedDestroy,*h.frame);
    h.session.resources.create("Handle",&second,orderedDestroy,*h.frame);
    auto p = plugin(); NativePluginDescriptor other(&p,"other");
    auto& frame = h.session.push(other,NativePhase::Invoke);
    EXPECT_THROW(h.session.resources.get(resource,"Handle",frame),NativeError);
    h.session.pop();
  }
  EXPECT_EQ(closeOrder,"BA");
}
