#include <sqlitepp/sqlitepp.hpp>

#include <iostream>
#include <string>

int main()
{
  sqlitepp::Database db("example.db");

  db.run(
      "CREATE TABLE IF NOT EXISTS users ("
      "id INTEGER PRIMARY KEY, "
      "name TEXT NOT NULL"
      ");");

  db.run("DELETE FROM users;");
  db.run("INSERT INTO users (name) VALUES (?);", "Alice");
  db.run("INSERT INTO users (name) VALUES (?);", "Bob");
  db.run("INSERT INTO users (name) VALUES (?);", "Charlie");

  auto users = db.all<int, std::string>(
      "SELECT id, name FROM users ORDER BY id;");

  for (const auto &[id, name] : users)
  {
    std::cout << id << " => " << name << "\n";
  }

  return 0;
}
