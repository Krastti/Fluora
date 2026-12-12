#include <gtest/gtest.h>
#include "NativeSupport.h"
using namespace nativeTest;
TEST(NativeHostIoTests, UsesProvidedStreamsPreservesBytesAndReportsEof) {
  Harness h; h.input.str("a\r\nlast"); FluoraValueId result{}; uint32_t eof{}; FluoraNativeError error{};
  ASSERT_EQ(h.host->readLine(h.session.id,h.frame->id,&result,&eof,&error),0); EXPECT_EQ(eof,0u);
  EXPECT_EQ(std::get<std::string>(h.session.values.get(result,*h.frame)),"a");
  ASSERT_EQ(h.host->readLine(h.session.id,h.frame->id,&result,&eof,&error),0); EXPECT_EQ(eof,0u);
  EXPECT_EQ(std::get<std::string>(h.session.values.get(result,*h.frame)),"last");
  ASSERT_EQ(h.host->readLine(h.session.id,h.frame->id,&result,&eof,&error),0); EXPECT_EQ(eof,1u);
  const std::string text("a\0b",3);
  EXPECT_EQ(h.host->writeBytes(h.session.id,h.frame->id,{text.data(),text.size()},&error),0);
  EXPECT_EQ(h.output.str(),text);
}
TEST(NativeHostIoTests, RejectsAbsentInputAndBrokenStreams) {
  Harness h; FluoraValueId result{}; uint32_t eof{}; FluoraNativeError error{};
  h.context.nativeInputAvailable = false;
  EXPECT_EQ(h.host->readLine(h.session.id,h.frame->id,&result,&eof,&error),6);
  h.context.nativeInputAvailable = true; h.input.setstate(std::ios::badbit);
  EXPECT_EQ(h.host->readLine(h.session.id,h.frame->id,&result,&eof,&error),6);
  h.output.setstate(std::ios::badbit);
  EXPECT_EQ(h.host->writeBytes(h.session.id,h.frame->id,bytes("x"),&error),6);
}
TEST(NativeHostIoTests, EnforcesInputLimitWhileReading) {
  Harness h; h.input.str("long line"); h.session.values.limits.stringBytes = 2;
  FluoraValueId result{}; uint32_t eof{}; FluoraNativeError error{};
  EXPECT_EQ(h.host->readLine(h.session.id,h.frame->id,&result,&eof,&error),4);
  EXPECT_EQ(result,0u);
}
