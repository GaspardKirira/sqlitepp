/**
 * @file test_basic.cpp
 * @brief Basic tests for sqlitepp.
 */

#include <sqlitepp/sqlitepp.hpp>

#include <cassert>
#include <string>
#include <vector>

static void test_open_memory_db()
{
  sqlitepp::Database db(":memory:");
  db.execute("CREATE TABLE t (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");
}

static void test_insert_and_select()
{
  sqlitepp::Database db(":memory:");
  db.execute("CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");

  {
    sqlitepp::Statement ins(db, "INSERT INTO users (id, name) VALUES (?, ?);");
    ins.bind(1, 1);
    ins.bind(2, std::string("alice"));
    // step() will return false when DONE for INSERT
    const bool has_row = ins.step();
    assert(!has_row);
  }

  {
    sqlitepp::Statement sel(db, "SELECT id, name FROM users WHERE id = ?;");
    sel.bind(1, 1);

    const bool has_row = sel.step();
    assert(has_row);

    const int id = sel.column_int(0);
    const std::string name = sel.column_text(1);

    assert(id == 1);
    assert(name == "alice");

    // No more rows
    assert(!sel.step());
  }
}

static void test_multiple_rows()
{
  sqlitepp::Database db(":memory:");
  db.execute("CREATE TABLE items (id INTEGER PRIMARY KEY, name TEXT NOT NULL);");
  db.execute("INSERT INTO items (id, name) VALUES (1, 'one');");
  db.execute("INSERT INTO items (id, name) VALUES (2, 'two');");

  sqlitepp::Statement sel(db, "SELECT id, name FROM items ORDER BY id ASC;");

  std::vector<std::string> names;
  while (sel.step())
  {
    const int id = sel.column_int(0);
    const std::string name = sel.column_text(1);

    if (id == 1)
      assert(name == "one");
    if (id == 2)
      assert(name == "two");

    names.push_back(name);
  }

  assert(names.size() == 2);
  assert(names[0] == "one");
  assert(names[1] == "two");
}

static void test_execute_invalid_sql_throws()
{
  sqlitepp::Database db(":memory:");

  bool threw = false;
  try
  {
    db.execute("THIS IS NOT SQL;");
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
    sqlitepp::Statement st(db, "SELECTE * FROM nope;");
    (void)st;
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
  test_execute_invalid_sql_throws();
  test_prepare_invalid_sql_throws();

  return 0;
}
