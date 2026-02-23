# sqlitepp

Minimal modern C++ wrapper for SQLite.

`sqlitepp` provides a lightweight RAII-based interface around the SQLite
C API.

Designed for:

-   Embedded databases
-   CLI tools
-   Local-first applications
-   Micro services
-   Edge systems

Header-only wrapper with explicit dependency on SQLite.

## Why sqlitepp?

Unlike using the raw SQLite C API directly, this library:

-   Uses RAII for safe resource management
-   Wraps `sqlite3` and `sqlite3_stmt`
-   Provides exception-based error handling
-   Supports prepared statements
-   Is move-safe
-   Keeps a minimal and predictable API
-   Adds zero abstraction overhead

It keeps things simple while removing boilerplate.

## Dependencies

`sqlitepp` is a header-only wrapper but requires:

-   SQLite3 development library
-   SQLite3 headers (`sqlite3.h`)

The wrapper links against the system SQLite library.

### Install SQLite

#### Ubuntu / Debian

``` bash
sudo apt install libsqlite3-dev
```

#### Fedora

``` bash
sudo dnf install sqlite-devel
```

#### macOS (Homebrew)

``` bash
brew install sqlite
```

#### Windows (vcpkg)

``` bash
vcpkg install sqlite3
```

Make sure SQLite is discoverable by CMake.

## Installation

### Using Vix Registry

``` bash
vix add gaspardkirira/sqlitepp
vix deps
```

### Manual

Clone the repository:

``` bash
git clone https://github.com/GaspardKirira/sqlitepp.git
```

Add the `include/` directory to your project and link SQLite.

## Quick Example

``` cpp
#include <sqlitepp/sqlitepp.hpp>
#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.execute("CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT);");

  sqlitepp::Statement insert(db,
      "INSERT INTO users (name) VALUES (?);");

  insert.bind(1, std::string("Alice"));
  insert.step();

  sqlitepp::Statement select(db,
      "SELECT id, name FROM users;");

  while (select.step())
  {
    std::cout << select.column_int(0)
              << " => "
              << select.column_text(1)
              << "\n";
  }
}
```

## Features

-   Header-only wrapper
-   RAII database and statement management
-   Prepared statement binding
-   Exception-based error reporting
-   Move semantics support
-   C++17 compatible
-   Thin abstraction over SQLite C API

## API Overview

``` cpp
sqlitepp::Database db("file.db");

db.execute("CREATE TABLE t (id INTEGER);");

sqlitepp::Statement stmt(db, "SELECT id FROM t;");

while (stmt.step())
{
  int id = stmt.column_int(0);
}
```

## Design Philosophy

sqlitepp focuses on:

-   Minimalism
-   Explicit ownership
-   No ORM features
-   No hidden allocations
-   Direct mapping to SQLite semantics

It is not an ORM.

It is a safe and modern wrapper around SQLite.

## Linking Notes

This library requires linking against SQLite.

CMake automatically tries:

-   `find_package(SQLite3)`
-   Fallback to linking `sqlite3`

If SQLite is not found, install the development package.

## Tests

Run:

``` bash
vix build
vix tests
```

## License

MIT License
Copyright (c) Gaspard Kirira

