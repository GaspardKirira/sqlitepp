/**
 * @file sqlite.hpp
 * @brief Minimal modern C++ wrapper for SQLite.
 *
 * sqlitepp provides a lightweight RAII-based interface
 * around the SQLite C API.
 *
 * Designed for:
 *  - Embedded databases
 *  - Micro services
 *  - Local-first applications
 *  - Tooling and CLI utilities
 *
 * Header-only.
 */

#pragma once

#include <sqlite3.h>

#include <string>
#include <stdexcept>
#include <vector>
#include <memory>

namespace sqlitepp
{

  /**
   * @brief SQLite exception.
   */
  class Error : public std::runtime_error
  {
  public:
    explicit Error(const std::string &msg)
        : std::runtime_error(msg)
    {
    }
  };

  /**
   * @brief RAII wrapper around sqlite3 database handle.
   */
  class Database
  {
  public:
    /**
     * @brief Open a database file.
     *
     * @throws sqlite::Error on failure.
     */
    explicit Database(const std::string &path)
    {
      if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK)
      {
        std::string msg = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw Error("sqlite::Database open failed: " + msg);
      }
    }

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    Database(Database &&other) noexcept
        : db_(other.db_)
    {
      other.db_ = nullptr;
    }

    Database &operator=(Database &&other) noexcept
    {
      if (this != &other)
      {
        close();
        db_ = other.db_;
        other.db_ = nullptr;
      }
      return *this;
    }

    ~Database()
    {
      close();
    }

    /**
     * @brief Execute a SQL statement without results.
     */
    void execute(const std::string &sql)
    {
      char *errMsg = nullptr;
      if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK)
      {
        std::string msg = errMsg ? errMsg : "unknown error";
        sqlite3_free(errMsg);
        throw Error("sqlite::execute failed: " + msg);
      }
    }

    sqlite3 *handle() const noexcept
    {
      return db_;
    }

  private:
    void close()
    {
      if (db_)
      {
        sqlite3_close(db_);
        db_ = nullptr;
      }
    }

    sqlite3 *db_{nullptr};
  };

  /**
   * @brief RAII wrapper for prepared statements.
   */
  class Statement
  {
  public:
    Statement(Database &db, const std::string &sql)
    {
      if (sqlite3_prepare_v2(db.handle(),
                             sql.c_str(),
                             -1,
                             &stmt_,
                             nullptr) != SQLITE_OK)
      {
        throw Error("sqlite::Statement prepare failed: " +
                    std::string(sqlite3_errmsg(db.handle())));
      }
    }

    Statement(const Statement &) = delete;
    Statement &operator=(const Statement &) = delete;

    ~Statement()
    {
      if (stmt_)
        sqlite3_finalize(stmt_);
    }

    /**
     * @brief Bind integer parameter.
     */
    void bind(int index, int value)
    {
      sqlite3_bind_int(stmt_, index, value);
    }

    /**
     * @brief Bind text parameter.
     */
    void bind(int index, const std::string &value)
    {
      sqlite3_bind_text(stmt_,
                        index,
                        value.c_str(),
                        -1,
                        SQLITE_TRANSIENT);
    }

    /**
     * @brief Step statement.
     * @return true if a row is available.
     */
    bool step()
    {
      int rc = sqlite3_step(stmt_);
      if (rc == SQLITE_ROW)
        return true;
      if (rc == SQLITE_DONE)
        return false;

      throw Error("sqlite::Statement step failed");
    }

    /**
     * @brief Get column as int.
     */
    int column_int(int index) const
    {
      return sqlite3_column_int(stmt_, index);
    }

    /**
     * @brief Get column as string.
     */
    std::string column_text(int index) const
    {
      const unsigned char *text =
          sqlite3_column_text(stmt_, index);

      return text ? reinterpret_cast<const char *>(text) : "";
    }

  private:
    sqlite3_stmt *stmt_{nullptr};
  };

} // namespace sqlitepp
