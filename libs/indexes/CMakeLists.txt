add_library(SecondLabIndexes STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/AlphabeticalIndex.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/PersonIndex.cpp"
)

target_include_directories(SecondLabIndexes PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(SecondLabIndexes PUBLIC Array BinaryTree SmartPointer)

set_target_properties(SecondLabIndexes PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")

if(BUILD_TESTING)
  add_executable(SecondLabTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/AlphabeticalIndexTests.cpp")

  target_link_libraries(SecondLabTests PRIVATE TestSupport SecondLabIndexes GTest::gtest_main)

  gtest_discover_tests(SecondLabTests PROPERTIES LABELS SecondLab)

  # Сохраняем прежние пути запуска после выделения компонентов
  set_target_properties(SecondLabTests
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
endif()
