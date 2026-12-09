add_library(SmartPointer INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/smart_pointers/UniquePtr.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/smart_pointers/UniquePtr.tpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/smart_pointers/SharedPtr.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/smart_pointers/SharedPtr.tpp"
)

target_include_directories(SmartPointer INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(BUILD_TESTING)
  add_executable(SmartPointersTests
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/SharedPtrTests.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/UniquePtrTests.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/SmartPointerSafetyTests.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/SharedPtrAllocationTests.cpp"
  )

  target_link_libraries(SmartPointersTests PRIVATE TestSupport SmartPointer Threads::Threads GTest::gtest_main)

  gtest_discover_tests(SmartPointersTests PROPERTIES LABELS SmartPointers)

  # Сохраняем прежние пути запуска после выделения компонентов
  set_target_properties(SmartPointersTests
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
endif()
