add_library(ThirdLabStateMachine INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/state_machine/StateMachine.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/state_machine/StateMachine.tpp"
)

target_include_directories(ThirdLabStateMachine INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(ThirdLabStateMachine INTERFACE Array Graph)

if(BUILD_TESTING)
  add_executable(ThirdLabTests
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/StateMachineTests.cpp"
  )

  target_link_libraries(ThirdLabTests PRIVATE ThirdLabPaths ThirdLabStateMachine GTest::gtest_main)

  gtest_discover_tests(ThirdLabTests PROPERTIES LABELS ThirdLab)

  # Сохраняем прежние пути запуска после выделения компонентов
  set_target_properties(ThirdLabTests
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
endif()
