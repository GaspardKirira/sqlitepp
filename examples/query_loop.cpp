#include <sqlitepp/sqlitepp.hpp>
#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.execute("CREATE TABLE numbers (value INTEGER);");

  for (int i = 0; i < 5; ++i)
  {
    sqlitepp::Statement insert(db,
                               "INSERT INTO numbers (value) VALUES (?);");
    insert.bind(1, i * 10);
    insert.step();
  }

  sqlitepp::Statement select(db,
                             "SELECT value FROM numbers;");

  int sum = 0;

  while (select.step())
  {
    sum += select.column_int(0);
  }

  std::cout << "Sum: " << sum << "\n";

  return 0;
}
