cmake_minimum_required(VERSION 3.20)
project(FluoraNativeMath LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(NativeMath MODULE nativeMath.cpp)

target_include_directories(NativeMath PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/fluora/include")

set_target_properties(NativeMath PROPERTIES PREFIX "" OUTPUT_NAME "native_math"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
foreach(configuration IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set_target_properties(NativeMath PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY_${configuration} "${CMAKE_CURRENT_BINARY_DIR}"
      RUNTIME_OUTPUT_DIRECTORY_${configuration} "${CMAKE_CURRENT_BINARY_DIR}")
endforeach()

# Программа лежит рядом с модулем и использует расширение текущей платформы
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/nativeSquare.flu" exampleSource)
string(REPLACE "native_math.so" "native_math${CMAKE_SHARED_MODULE_SUFFIX}" exampleSource "${exampleSource}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nativeSquare.flu" "${exampleSource}")

option(BUILD_TESTING "Собирать unit-тесты примера" OFF)
if(BUILD_TESTING)
  enable_testing()
  find_package(GTest REQUIRED)
  add_executable(NativeMathTests tests/NativeMathTests.cpp nativeMath.cpp)
  target_include_directories(NativeMathTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/fluora/include")
  target_link_libraries(NativeMathTests PRIVATE GTest::gtest_main)
  include(GoogleTest)
  gtest_discover_tests(NativeMathTests)
endif()
