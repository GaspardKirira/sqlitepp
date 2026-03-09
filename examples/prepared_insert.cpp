#include <sqlitepp/sqlitepp.hpp>

#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run(
      "CREATE TABLE items ("
      "id INTEGER PRIMARY KEY, "
      "name TEXT NOT NULL"
      ");");

  db.transaction([&]
                 {
                   auto insert = db.prepare(
                       "INSERT INTO items (id, name) VALUES (?, ?);");

                   insert.run(1, "keyboard");
                   insert.run(2, "mouse");
                   insert.run(3, "monitor"); });

  auto items = db.all<int, std::string>(
      "SELECT id, name FROM items ORDER BY id;");

  for (const auto &[id, name] : items)
  {
    std::cout << id << " => " << name << "\n";
  }

  return 0;
}
