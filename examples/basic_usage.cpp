#include <sqlitepp/sqlitepp.hpp>
#include <iostream>

int main()
{
  sqlitepp::Database db("example.db");

  db.execute("CREATE TABLE IF NOT EXISTS users ("
             "id INTEGER PRIMARY KEY, "
             "name TEXT NOT NULL);");

  db.execute("INSERT INTO users (name) VALUES ('Alice');");

  sqlitepp::Statement stmt(db, "SELECT id, name FROM users;");

  while (stmt.step())
  {
    std::cout << stmt.column_int(0)
              << " => "
              << stmt.column_text(1)
              << "\n";
  }

  return 0;
}
