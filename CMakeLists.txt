cmake_minimum_required(VERSION 3.20)
project(sqlite LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(sqlite INTERFACE)
add_library(sqlite::sqlite ALIAS sqlite)

target_include_directories(sqlite INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

if (MSVC)
  target_compile_options(sqlite INTERFACE /W4 /permissive-)
else()
  target_compile_options(sqlite INTERFACE -Wall -Wextra -Wpedantic)
endif()

# --- SQLite dependency ---
# Prefer CMake package if available
find_package(SQLite3 QUIET)

if (SQLite3_FOUND)
  target_link_libraries(sqlite INTERFACE SQLite::SQLite3)
else()
  # Fallback: try linking the plain library name on Unix-like systems
  # (Requires sqlite3 installed on the system)
  if (UNIX OR APPLE)
    target_link_libraries(sqlite INTERFACE sqlite3)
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

add_executable(sqlite_basic_test tests/test_basic.cpp)
target_link_libraries(sqlite_basic_test PRIVATE sqlite::sqlite)
add_test(NAME sqlite.basic COMMAND sqlite_basic_test)
