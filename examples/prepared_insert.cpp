#include <sqlite/sqlite.hpp>
#include <iostream>

int main()
{
  sqlite::Database db(":memory:");

  db.execute("CREATE TABLE items (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");

  {
    sqlite::Statement insert(db,
                             "INSERT INTO items (id, name) VALUES (?, ?);");

    insert.bind(1, 1);
    insert.bind(2, std::string("keyboard"));
    insert.step();
  }

  {
    sqlite::Statement insert(db,
                             "INSERT INTO items (id, name) VALUES (?, ?);");

    insert.bind(1, 2);
    insert.bind(2, std::string("mouse"));
    insert.step();
  }

  sqlite::Statement select(db,
                           "SELECT id, name FROM items ORDER BY id;");

  while (select.step())
  {
    std::cout << select.column_int(0)
              << " => "
              << select.column_text(1)
              << "\n";
  }

  return 0;
}
