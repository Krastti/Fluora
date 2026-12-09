add_library(DataStructuresGuiWidgets STATIC
    src/AlphabeticalIndexWidget.cpp
    src/PersonIndexWidget.cpp
    src/GraphWidget.cpp
    src/GraphScene.cpp
)
target_include_directories(DataStructuresGuiWidgets PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(DataStructuresGuiWidgets
    PUBLIC ThirdLabPaths Qt6::Widgets Qt6::Concurrent
    PRIVATE SecondLabIndexes
)
set_target_properties(DataStructuresGuiWidgets PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
add_executable(DataStructuresGui src/main.cpp)
target_link_libraries(DataStructuresGui PRIVATE DataStructuresGuiWidgets)
set_target_properties(DataStructuresGui PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")

if(BUILD_TESTING)
  add_executable(GuiTests tests/GuiTests.cpp)
  target_link_libraries(GuiTests PRIVATE DataStructuresGuiWidgets GTest::gtest)
  set_target_properties(GuiTests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
  add_test(NAME GuiTests COMMAND GuiTests)
  add_dependencies(UnitTests GuiTests)
  set_tests_properties(GuiTests PROPERTIES LABELS GUI ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
endif()
