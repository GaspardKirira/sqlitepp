#include <sqlitepp/sqlitepp.hpp>

#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run(
      "CREATE TABLE users ("
      "id INTEGER PRIMARY KEY, "
      "name TEXT NOT NULL);");

  db.run("INSERT INTO users (name) VALUES (?);", "Alice");

  auto [id, name] = db.one<int, std::string>(
      "SELECT id, name FROM users WHERE name = ?;",
      "Alice");

  std::cout << id << " => " << name << "\n";

  return 0;
}
