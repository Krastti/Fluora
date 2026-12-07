cmake_minimum_required(VERSION 3.20)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

project(DataStructures)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

if(BUILD_TESTING)
  find_package(GTest QUIET)
  if (NOT GTest_FOUND)
      include(FetchContent)
      FetchContent_Declare(
              googletest
              URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
      )
      set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
      FetchContent_MakeAvailable(googletest)
  endif()
endif()


# Бинарники

add_library(Sequence INTERFACE
        DataStructures/Sequence/Sequence.h
        DataStructures/Sequence/ArraySequence.h
        DataStructures/Sequence/ArraySequence.tpp
)

add_library(BinaryTree INTERFACE
        Labs/FirstLab/headers/BinaryTree.h
        Labs/FirstLab/headers/BinaryTree.tpp
        Labs/FirstLab/headers/RedBlackTree.h
        Labs/FirstLab/headers/RedBlackTree.tpp
        Labs/FirstLab/headers/Set.h
        Labs/FirstLab/headers/Set.tpp
)

add_library(Stack INTERFACE
        DataStructures/Stack/stack.h
        DataStructures/Stack/stack.tpp
)

add_library(Array INTERFACE
        DataStructures/Array/Array.h
        DataStructures/Array/Array.tpp
)

add_library(SmartPointer INTERFACE
        Labs/SmartPointers/include/UniquePtr.h
        Labs/SmartPointers/include/UniquePtr.tpp
        Labs/SmartPointers/include/SharedPtr.h
        Labs/SmartPointers/include/SharedPtr.tpp
)

add_library(Optional INTERFACE
        DataStructures/Optional/Optional.h
        DataStructures/Optional/Optional.tpp
)

add_library(Graph INTERFACE
        DataStructures/Graph/Graph.h
        DataStructures/Graph/AGraph.h
        DataStructures/Graph/AGraph.tpp
)

add_library(ThirdLabPaths INTERFACE
        Labs/ThirdLab/headers/algoritms/ShortestPath.h
        Labs/ThirdLab/headers/algoritms/ShortestPath.tpp
)

add_library(ThirdLabStateMachine INTERFACE
        Labs/ThirdLab/headers/StateMachine/StateMachine.h
        Labs/ThirdLab/headers/StateMachine/StateMachine.tpp
)

foreach(module IN ITEMS Array Sequence Stack Optional Graph)
  target_include_directories(${module} INTERFACE DataStructures)
endforeach()
target_include_directories(SmartPointer INTERFACE Labs/SmartPointers/include)

target_include_directories(BinaryTree INTERFACE Labs/FirstLab/headers)
target_link_libraries(BinaryTree INTERFACE Array Stack)
target_link_libraries(Graph INTERFACE Array BinaryTree)
target_include_directories(ThirdLabPaths INTERFACE Labs/ThirdLab/headers/algoritms)
target_link_libraries(ThirdLabPaths INTERFACE Graph Optional)
target_include_directories(ThirdLabStateMachine INTERFACE Labs/ThirdLab/headers)
target_link_libraries(ThirdLabStateMachine INTERFACE Array Graph)

add_library(SecondLabIndexes STATIC
        Labs/SecondLab/source/AlphabeticalIndex.cpp
        Labs/SecondLab/source/PersonIndex.cpp
)
target_include_directories(SecondLabIndexes PUBLIC Labs/SecondLab/include)
target_link_libraries(SecondLabIndexes PUBLIC Array BinaryTree SmartPointer)

# Общая реализация для CLI, GUI и тестов интерпретатора.
add_subdirectory(Interpreter)

# Тесты

if(BUILD_TESTING)
  find_package(Threads REQUIRED)
  include(GoogleTest)

  add_executable(ArrayTests DataStructures/tests/Array/ArrayTests.cpp)
  target_link_libraries(ArrayTests PRIVATE Array GTest::gtest_main)
  gtest_discover_tests(ArrayTests PROPERTIES LABELS Array)

  add_executable(DictTests DataStructures/tests/Dict/DictTests.cpp)
  target_link_libraries(DictTests PRIVATE Array BinaryTree GTest::gtest_main)
  gtest_discover_tests(DictTests PROPERTIES LABELS Dict)

  add_executable(HashTableTests DataStructures/tests/HashTable/HashTableTests.cpp)
  target_link_libraries(HashTableTests PRIVATE Array BinaryTree GTest::gtest_main)
  gtest_discover_tests(HashTableTests PROPERTIES LABELS HashTable)

  # Замеры запускаются явно и не входят в обычный CTest
  add_executable(DictionaryBenchmarks EXCLUDE_FROM_ALL
          DataStructures/tests/HashTable/DictionaryBenchmarks.cpp)
  target_link_libraries(DictionaryBenchmarks PRIVATE Array BinaryTree GTest::gtest_main)

  add_executable(StackTests DataStructures/tests/Stack/StackTests.cpp)
  target_link_libraries(StackTests PRIVATE Stack GTest::gtest_main)
  gtest_discover_tests(StackTests PROPERTIES LABELS Stack)

  add_executable(EnumeratorTests DataStructures/tests/Iterator/EnumeratorTests.cpp)
  target_include_directories(EnumeratorTests PRIVATE DataStructures/Iterator)
  target_link_libraries(EnumeratorTests PRIVATE GTest::gtest_main)
  gtest_discover_tests(EnumeratorTests PROPERTIES LABELS Iterator)

  add_executable(TreesTests
          Labs/FirstLab/tests/BinaryTreeTests.cpp
          Labs/FirstLab/tests/RedBlackTree.cpp
          Labs/FirstLab/tests/SetTests.cpp
          DataStructures/tests/AllocationFailure.cpp
  )
  target_link_libraries(TreesTests PRIVATE BinaryTree GTest::gtest_main)
  gtest_discover_tests(TreesTests PROPERTIES LABELS Trees)

  add_executable(SmartPointersTests
          Labs/SmartPointers/tests/SharedPtrTests.cpp
          Labs/SmartPointers/tests/UniquePtrTests.cpp
          Labs/SmartPointers/tests/SmartPointerSafetyTests.cpp
          Labs/SmartPointers/tests/SharedPtrAllocationTests.cpp
  )
  target_link_libraries(SmartPointersTests PRIVATE SmartPointer Threads::Threads GTest::gtest_main)
  gtest_discover_tests(SmartPointersTests PROPERTIES LABELS SmartPointers)

  add_executable(SecondLabTests Labs/SecondLab/tests/AlphabeticalIndexTests.cpp)
  target_link_libraries(SecondLabTests PRIVATE SecondLabIndexes GTest::gtest_main)
  gtest_discover_tests(SecondLabTests PROPERTIES LABELS SecondLab)

  add_executable(ThirdLabTests
          Labs/ThirdLab/tests/StateMachineTests.cpp
  )
  target_link_libraries(ThirdLabTests PRIVATE ThirdLabPaths ThirdLabStateMachine GTest::gtest_main)
  gtest_discover_tests(ThirdLabTests PROPERTIES LABELS ThirdLab)

  add_custom_target(UnitTests DEPENDS
          ArrayTests HashTableTests StackTests EnumeratorTests TreesTests InterpreterTests SmartPointersTests SecondLabTests ThirdLabTests
  )

endif()

# Графические приложения собираются отдельно.
option(BUILD_GUI "Build Qt 6 Widgets application" OFF)
if(BUILD_GUI)
  find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Concurrent)
  add_executable(TreesGui GUI/source/TreesGui.cpp)
  target_link_libraries(TreesGui PRIVATE BinaryTree Qt6::Widgets Qt6::Concurrent)

  add_library(DataStructuresGuiWidgets STATIC
          GUI/source/AlphabeticalIndexWidget.cpp
          GUI/source/PersonIndexWidget.cpp
          GUI/source/GraphWidget.cpp
          GUI/source/GraphScene.cpp
  )
  target_include_directories(DataStructuresGuiWidgets PUBLIC GUI/include)
  target_link_libraries(DataStructuresGuiWidgets
      PUBLIC ThirdLabPaths Qt6::Widgets Qt6::Concurrent
      PRIVATE SecondLabIndexes
  )
  add_executable(DataStructuresGui GUI/source/main.cpp)
  target_link_libraries(DataStructuresGui PRIVATE DataStructuresGuiWidgets)
  if(BUILD_TESTING)
    add_executable(MiniLangGuiTests GUI/tests/MiniLangGuiTests.cpp)
    target_link_libraries(MiniLangGuiTests PRIVATE MiniLangCore Qt6::Widgets GTest::gtest)
    add_test(NAME MiniLangGuiTests COMMAND MiniLangGuiTests)
    add_dependencies(UnitTests MiniLangGuiTests)
    set_tests_properties(MiniLangGuiTests PROPERTIES LABELS "GUI;Interpreter"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(GuiTests GUI/tests/GuiTests.cpp)
    target_link_libraries(GuiTests PRIVATE DataStructuresGuiWidgets GTest::gtest)
    add_test(NAME GuiTests COMMAND GuiTests)
    add_dependencies(UnitTests GuiTests)
    set_tests_properties(GuiTests PROPERTIES LABELS GUI ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
  endif()
endif()
