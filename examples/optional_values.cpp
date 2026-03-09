#include <sqlitepp/sqlitepp.hpp>

#include <iostream>
#include <optional>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run(
      "CREATE TABLE users ("
      "id INTEGER PRIMARY KEY, "
      "name TEXT);");

  db.run("INSERT INTO users VALUES (?, ?);", 1, "Alice");
  db.run("INSERT INTO users VALUES (?, ?);", 2, nullptr);

  auto rows = db.all<int, std::optional<std::string>>(
      "SELECT id, name FROM users ORDER BY id;");

  for (auto &[id, name] : rows)
  {
    std::cout << id << " => ";

    if (name)
      std::cout << *name;
    else
      std::cout << "NULL";

    std::cout << "\n";
  }

  return 0;
}
