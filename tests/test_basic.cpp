/**
 * @file test_basic.cpp
 * @brief Basic tests for sqlitepp.
 */

#include <sqlitepp/sqlitepp.hpp>

#include <cassert>
#include <string>
#include <tuple>
#include <vector>

static void test_open_memory_db()
{
  sqlitepp::Database db(":memory:");
  db.run("CREATE TABLE t (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");
}

static void test_insert_and_select()
{
  sqlitepp::Database db(":memory:");
  db.run("CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");

  db.run("INSERT INTO users (id, name) VALUES (?, ?);", 1, "alice");

  auto [id, name] = db.one<int, std::string>(
      "SELECT id, name FROM users WHERE id = ?;",
      1);

  assert(id == 1);
  assert(name == "alice");
}

static void test_multiple_rows()
{
  sqlitepp::Database db(":memory:");
  db.run("CREATE TABLE items (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");
  db.run("INSERT INTO items (id, name) VALUES (?, ?);", 1, "one");
  db.run("INSERT INTO items (id, name) VALUES (?, ?);", 2, "two");

  auto rows = db.all<int, std::string>(
      "SELECT id, name FROM items ORDER BY id ASC;");

  assert(rows.size() == 2);

  assert(std::get<0>(rows[0]) == 1);
  assert(std::get<1>(rows[0]) == "one");

  assert(std::get<0>(rows[1]) == 2);
  assert(std::get<1>(rows[1]) == "two");
}

static void test_value_count()
{
  sqlitepp::Database db(":memory:");
  db.run("CREATE TABLE numbers (value INTEGER);");

  db.run("INSERT INTO numbers (value) VALUES (?);", 10);
  db.run("INSERT INTO numbers (value) VALUES (?);", 20);
  db.run("INSERT INTO numbers (value) VALUES (?);", 30);

  const int count = db.value<int>("SELECT COUNT(*) FROM numbers;");
  const int sum = db.value<int>("SELECT SUM(value) FROM numbers;");

  assert(count == 3);
  assert(sum == 60);
}

static void test_transaction()
{
  sqlitepp::Database db(":memory:");
  db.run("CREATE TABLE logs (id INTEGER PRIMARY KEY, message TEXT NOT NULL);");

  db.transaction([&]
                 {
                   db.run("INSERT INTO logs (message) VALUES (?);", "start");
                   db.run("INSERT INTO logs (message) VALUES (?);", "finish"); });

  const int count = db.value<int>("SELECT COUNT(*) FROM logs;");
  assert(count == 2);
}

static void test_run_invalid_sql_throws()
{
  sqlitepp::Database db(":memory:");

  bool threw = false;

  try
  {
    db.run("THIS IS NOT SQL;");
  }
  catch (const sqlitepp::Error &)
  {
    threw = true;
  }

  assert(threw);
}

static void test_prepare_invalid_sql_throws()
{
  sqlitepp::Database db(":memory:");

  bool threw = false;

  try
  {
    auto stmt = db.prepare("SELECTE * FROM nope;");
    (void)stmt;
  }
  catch (const sqlitepp::Error &)
  {
    threw = true;
  }

  assert(threw);
}

int main()
{
  test_open_memory_db();
  test_insert_and_select();
  test_multiple_rows();
  test_value_count();
  test_transaction();
  test_run_invalid_sql_throws();
  test_prepare_invalid_sql_throws();

  return 0;
}
