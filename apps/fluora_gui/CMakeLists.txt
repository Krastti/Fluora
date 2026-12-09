add_executable(FluoraGui src/MiniLangGui.cpp)
target_link_libraries(FluoraGui PRIVATE FluoraCore Qt6::Widgets)
set_target_properties(FluoraGui PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/Interpreter")

if(BUILD_TESTING)
  add_executable(MiniLangGuiTests tests/MiniLangGuiTests.cpp)
  target_link_libraries(MiniLangGuiTests PRIVATE FluoraCore Qt6::Widgets GTest::gtest)
  set_target_properties(MiniLangGuiTests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
  add_test(NAME MiniLangGuiTests COMMAND MiniLangGuiTests)
  add_dependencies(UnitTests MiniLangGuiTests)
  set_tests_properties(MiniLangGuiTests PROPERTIES LABELS "GUI;Interpreter"
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
endif()
