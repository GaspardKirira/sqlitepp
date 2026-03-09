#include <sqlitepp/sqlitepp.hpp>

#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run("CREATE TABLE numbers (value INTEGER);");

  for (int i = 0; i < 5; ++i)
  {
    db.run("INSERT INTO numbers (value) VALUES (?);", i * 10);
  }

  int sum = db.value<int>("SELECT SUM(value) FROM numbers;");

  std::cout << "Sum: " << sum << "\n";

  return 0;
}
