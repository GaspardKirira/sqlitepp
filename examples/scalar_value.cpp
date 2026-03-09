#include <sqlitepp/sqlitepp.hpp>

#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run("CREATE TABLE numbers (value INTEGER);");

  db.run("INSERT INTO numbers VALUES (?);", 10);
  db.run("INSERT INTO numbers VALUES (?);", 20);
  db.run("INSERT INTO numbers VALUES (?);", 30);

  int count = db.value<int>("SELECT COUNT(*) FROM numbers;");
  int sum = db.value<int>("SELECT SUM(value) FROM numbers;");

  std::cout << "count = " << count << "\n";
  std::cout << "sum   = " << sum << "\n";

  return 0;
}
