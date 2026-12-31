cmake_minimum_required(VERSION 3.10)

project(emock LANGUAGES C CXX)

set(EMOCK_XUNIT "STDEXCEPT" CACHE STRING "Test framework failure reporter: STDEXCEPT, gtest, cpputest, cppunit, or testngpp.")

add_subdirectory(src)

install(DIRECTORY include/emock DESTINATION include
        PATTERN ".svn" EXCLUDE)
