cmake_minimum_required(VERSION 3.20)
project(sqlitepp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(sqlitepp INTERFACE)
add_library(sqlitepp::sqlitepp ALIAS sqlitepp)

target_include_directories(sqlitepp INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

if (MSVC)
  target_compile_options(sqlitepp INTERFACE /W4 /permissive-)
else()
  target_compile_options(sqlitepp INTERFACE -Wall -Wextra -Wpedantic)
endif()

find_package(SQLite3 QUIET)

if (SQLite3_FOUND)
  target_link_libraries(sqlitepp INTERFACE SQLite::SQLite3)
else()
  if (UNIX OR APPLE)
    target_link_libraries(sqlitepp INTERFACE sqlite3)
  else()
    message(FATAL_ERROR
      "SQLite3 not found. Install SQLite3 dev package or provide SQLite3 via vcpkg/Conan.\n"
      "On Ubuntu: sudo apt-get install libsqlite3-dev\n"
      "On macOS: brew install sqlite\n"
      "On Windows: use vcpkg install sqlite3"
    )
  endif()
endif()

include(CTest)
enable_testing()

add_executable(sqlitepp_basic_test tests/test_basic.cpp)
target_link_libraries(sqlitepp_basic_test PRIVATE sqlitepp::sqlitepp)
add_test(NAME sqlitepp.basic COMMAND sqlitepp_basic_test)

set(SQLITEPP_EXAMPLES
  basic_usage
  bulk_insert
  one_row
  optional_values
  prepared_insert
  query_loop
  scalar_value
  transactions
)

foreach(example IN LISTS SQLITEPP_EXAMPLES)
  add_executable(sqlitepp_example_${example} examples/${example}.cpp)
  target_link_libraries(sqlitepp_example_${example} PRIVATE sqlitepp::sqlitepp)
endforeach()
