add_library(Sequence INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/sequence/Sequence.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/sequence/ArraySequence.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/sequence/ArraySequence.tpp"
)

add_library(BinaryTree INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/trees/BinaryTreeBase.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/trees/BinaryTreeBase.tpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/trees/BinaryTree.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/trees/BinaryTree.tpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/trees/RedBlackTree.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/trees/RedBlackTree.tpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/sets/Set.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/sets/Set.tpp"
)

add_library(Stack INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/stack/stack.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/stack/stack.tpp"
)

add_library(Array INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/array/Array.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/array/Array.tpp"
)

add_library(Optional INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/optional/Optional.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/optional/Optional.tpp"
)

add_library(Graph INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/graph/Graph.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/graph/IGraph.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/graph/Graph.tpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ds/graph/NodeVicinity.tpp"
)

target_include_directories(BinaryTree INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(BinaryTree INTERFACE Array Stack)

target_link_libraries(Graph INTERFACE Array BinaryTree)

foreach(module IN ITEMS Array Sequence Stack Optional Graph)
  target_include_directories(${module} INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
endforeach()

if(BUILD_TESTING)
  add_executable(GraphTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/graph/GraphTests.cpp")
  target_link_libraries(GraphTests PRIVATE Graph GTest::gtest_main)
  gtest_discover_tests(GraphTests PROPERTIES LABELS Graph)

  add_executable(ArrayTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/array/ArrayTests.cpp")

  target_link_libraries(ArrayTests PRIVATE TestSupport Array GTest::gtest_main)

  gtest_discover_tests(ArrayTests PROPERTIES LABELS Array)

  add_executable(DictTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/dict/DictTests.cpp")

  target_link_libraries(DictTests PRIVATE Array BinaryTree GTest::gtest_main)

  gtest_discover_tests(DictTests PROPERTIES LABELS Dict)

  add_executable(HashTableTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/hash_table/HashTableTests.cpp")

  target_link_libraries(HashTableTests PRIVATE Array BinaryTree GTest::gtest_main)

  gtest_discover_tests(HashTableTests PROPERTIES LABELS HashTable)

  # Замеры запускаются явно и не входят в обычный CTest
  add_executable(DictionaryBenchmarks EXCLUDE_FROM_ALL
      "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/DictionaryBenchmarks.cpp")

  target_link_libraries(DictionaryBenchmarks PRIVATE Array BinaryTree GTest::gtest_main)

  add_executable(StackTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/stack/StackTests.cpp")

  target_link_libraries(StackTests PRIVATE Stack GTest::gtest_main)

  gtest_discover_tests(StackTests PROPERTIES LABELS Stack)

  add_executable(EnumeratorTests "${CMAKE_CURRENT_SOURCE_DIR}/tests/iterator/EnumeratorTests.cpp")

  target_link_libraries(EnumeratorTests PRIVATE Array GTest::gtest_main)

  gtest_discover_tests(EnumeratorTests PROPERTIES LABELS Iterator)

  add_executable(TreesTests
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/trees/BinaryTreeTests.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/trees/RedBlackTree.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/trees/SetTests.cpp"
      "${PROJECT_SOURCE_DIR}/tests/support/AllocationFailure.cpp"
  )

  target_link_libraries(TreesTests PRIVATE TestSupport BinaryTree GTest::gtest_main)

  gtest_discover_tests(TreesTests PROPERTIES LABELS Trees)

  # Сохраняем прежние пути запуска после выделения компонентов
  set_target_properties(ArrayTests DictTests HashTableTests DictionaryBenchmarks StackTests EnumeratorTests TreesTests
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
endif()
