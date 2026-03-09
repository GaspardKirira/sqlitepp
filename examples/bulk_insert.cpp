#include <sqlitepp/sqlitepp.hpp>

#include <iostream>

int main()
{
  sqlitepp::Database db(":memory:");

  db.run("CREATE TABLE numbers (value INTEGER);");

  db.transaction([&]
                 {
                   auto insert = db.prepare(
                       "INSERT INTO numbers (value) VALUES (?);");

                   for (int i = 0; i < 10000; ++i)
                   {
                     insert.run(i);
                   } });

  int count = db.value<int>("SELECT COUNT(*) FROM numbers;");

  std::cout << "Inserted rows: " << count << "\n";

  return 0;
}
