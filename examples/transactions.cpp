#include <sqlitepp/sqlitepp.hpp>

#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run(
      "CREATE TABLE logs ("
      "id INTEGER PRIMARY KEY, "
      "message TEXT);");

  db.transaction([&]
                 {
                   db.run("INSERT INTO logs (message) VALUES (?);", "start");
                   db.run("INSERT INTO logs (message) VALUES (?);", "process");
                   db.run("INSERT INTO logs (message) VALUES (?);", "finish"); });

  auto rows = db.all<int, std::string>(
      "SELECT id, message FROM logs ORDER BY id;");

  for (auto &[id, message] : rows)
  {
    std::cout << id << " => " << message << "\n";
  }

  return 0;
}
