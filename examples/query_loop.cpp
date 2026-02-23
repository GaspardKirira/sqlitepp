#include <sqlite/sqlite.hpp>
#include <iostream>

int main()
{
  sqlite::Database db(":memory:");

  db.execute("CREATE TABLE numbers (value INTEGER);");

  for (int i = 0; i < 5; ++i)
  {
    sqlite::Statement insert(db,
                             "INSERT INTO numbers (value) VALUES (?);");
    insert.bind(1, i * 10);
    insert.step();
  }

  sqlite::Statement select(db,
                           "SELECT value FROM numbers;");

  int sum = 0;

  while (select.step())
  {
    sum += select.column_int(0);
  }

  std::cout << "Sum: " << sum << "\n";

  return 0;
}
