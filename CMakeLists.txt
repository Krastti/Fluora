cmake_minimum_required(VERSION 3.20)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

project(DataStructures)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GUI "Build Qt 6 Widgets application" OFF)
option(FLUORA_AUTO_INSTALL "Обновлять fluora после сборки" OFF)
include(CTest)
include(cmake/Dependencies.cmake)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

add_subdirectory(libs/data_structures)
add_subdirectory(libs/smart_pointers)
add_subdirectory(libs/indexes)
add_subdirectory(libs/graph_algorithms)
add_subdirectory(libs/state_machine)
add_subdirectory(libs/fluora)
add_subdirectory(apps/fluora_cli)

if(BUILD_TESTING)
  add_custom_target(UnitTests DEPENDS
      ArrayTests DictTests HashTableTests StackTests EnumeratorTests TreesTests
      InterpreterTests SmartPointersTests SecondLabTests ThirdLabTests
  )
endif()

if(BUILD_GUI)
  find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Concurrent)
  add_subdirectory(apps/trees_gui)
  add_subdirectory(apps/fluora_gui)
  add_subdirectory(apps/data_structures_gui)
endif()
