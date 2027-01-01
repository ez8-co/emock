cmake_minimum_required(VERSION 3.14)

project(emock LANGUAGES C CXX)

set(EMOCK_XUNIT "STDEXCEPT" CACHE STRING "Test framework failure reporter: STDEXCEPT, gtest, cpputest, cppunit, or testngpp.")
option(EMOCK_BUILD_TESTS "Build EMOCK GoogleTest unit-test suite" OFF)

if(EMOCK_BUILD_TESTS OR EMOCK_XUNIT STREQUAL "gtest" OR EMOCK_XUNIT STREQUAL "GTEST")
  if(NOT DEFINED EMOCK_XUNIT_HOME OR EMOCK_XUNIT_HOME STREQUAL "")
    include(FetchContent)
    FetchContent_Declare(
      googletest
      URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    set(EMOCK_GTEST_FETCHED ON)
  endif()
endif()

add_subdirectory(src)

if(EMOCK_BUILD_TESTS)
  enable_testing()
  add_executable(emock_gtest tests/gtest/emock_gtest.cpp)
  target_include_directories(emock_gtest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(emock_gtest PRIVATE emock GTest::gtest_main)
  if(MSVC)
    target_compile_options(emock_gtest PRIVATE /std:c++17 /Od /Ob0 /Zi /vmg)
    target_compile_definitions(emock_gtest PRIVATE MSVC_VMG_ENABLED WIN64)
    target_link_options(emock_gtest PRIVATE /DEBUG)
    target_link_libraries(emock_gtest PRIVATE dbghelp)
  else()
    target_compile_options(emock_gtest PRIVATE -std=c++17 -O0 -fno-inline -g -funwind-tables)
    if(UNIX AND NOT APPLE)
      target_link_options(emock_gtest PRIVATE -rdynamic)
    endif()
  endif()
  include(GoogleTest)
  gtest_discover_tests(emock_gtest)
endif()

install(DIRECTORY include/emock DESTINATION include
        PATTERN ".svn" EXCLUDE)
