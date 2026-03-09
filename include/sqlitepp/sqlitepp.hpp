/**
 * @file sqlitepp.hpp
 * @brief Minimal modern C++ wrapper for SQLite with a very simple high-level API.
 *
 * sqlitepp is a lightweight RAII-based wrapper around the SQLite C API.
 *
 * Design goals:
 * - Very simple user-facing API
 * - Good defaults for everyday use
 * - Prepared statements for performance-sensitive paths
 * - Header-only
 * - Minimal overhead
 *
 * Main high-level API:
 * - db.run(sql, args...)
 * - db.value<T>(sql, args...)
 * - db.one<Ts...>(sql, args...)
 * - db.all<Ts...>(sql, args...)
 * - db.prepare(sql)
 * - db.transaction(fn)
 */

#pragma once

#include <sqlite3.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace sqlitepp
{

  class PreparedStatement;

  /**
   * @brief SQLite exception.
   */
  class Error : public std::runtime_error
  {
  public:
    explicit Error(const std::string &message)
        : std::runtime_error(message)
    {
    }
  };

  namespace detail
  {

    template <typename T>
    using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

    template <typename...>
    inline constexpr bool always_false_v = false;

    template <typename... Ts>
    struct row_result;

    template <typename T>
    struct row_result<T>
    {
      using type = T;
    };

    template <typename T1, typename T2, typename... Ts>
    struct row_result<T1, T2, Ts...>
    {
      using type = std::tuple<T1, T2, Ts...>;
    };

    template <typename... Ts>
    using row_result_t = typename row_result<Ts...>::type;

    template <typename T>
    struct is_optional : std::false_type
    {
    };

    template <typename T>
    struct is_optional<std::optional<T>> : std::true_type
    {
    };

    template <typename T>
    inline constexpr bool is_optional_v = is_optional<T>::value;

    template <typename T>
    struct optional_inner
    {
      using type = T;
    };

    template <typename T>
    struct optional_inner<std::optional<T>>
    {
      using type = T;
    };

    template <typename T>
    using optional_inner_t = typename optional_inner<T>::type;

    template <typename T>
    struct is_c_string_array : std::false_type
    {
    };

    template <std::size_t N>
    struct is_c_string_array<char[N]> : std::true_type
    {
    };

    template <std::size_t N>
    struct is_c_string_array<const char[N]> : std::true_type
    {
    };

    template <typename T>
    inline constexpr bool is_c_string_array_v = is_c_string_array<T>::value;

    inline std::string sqlite_message(sqlite3 *db, const std::string &prefix)
    {
      if (db == nullptr)
      {
        return prefix + ": unknown SQLite error";
      }

      const char *msg = sqlite3_errmsg(db);
      return prefix + ": " + std::string(msg ? msg : "unknown SQLite error");
    }

    inline void throw_db_error(sqlite3 *db, const std::string &prefix)
    {
      throw Error(sqlite_message(db, prefix));
    }

    inline void throw_stmt_error(sqlite3_stmt *stmt, const std::string &prefix)
    {
      sqlite3 *db = sqlite3_db_handle(stmt);
      throw_db_error(db, prefix);
    }

    template <typename T>
    inline void bind_value(sqlite3_stmt *stmt, int index, T &&value)
    {
      using U = remove_cvref_t<T>;
      int rc = SQLITE_ERROR;

      if constexpr (std::is_same_v<U, std::nullptr_t>)
      {
        rc = sqlite3_bind_null(stmt, index);
      }
      else if constexpr (std::is_same_v<U, bool>)
      {
        rc = sqlite3_bind_int(stmt, index, value ? 1 : 0);
      }
      else if constexpr (std::is_integral_v<U> && sizeof(U) <= sizeof(int) &&
                         !std::is_same_v<U, bool>)
      {
        rc = sqlite3_bind_int(stmt, index, static_cast<int>(value));
      }
      else if constexpr (std::is_integral_v<U> && sizeof(U) > sizeof(int))
      {
        rc = sqlite3_bind_int64(stmt, index, static_cast<sqlite3_int64>(value));
      }
      else if constexpr (std::is_floating_point_v<U>)
      {
        rc = sqlite3_bind_double(stmt, index, static_cast<double>(value));
      }
      else if constexpr (std::is_same_v<U, std::string>)
      {
        rc = sqlite3_bind_text(stmt,
                               index,
                               value.c_str(),
                               static_cast<int>(value.size()),
                               SQLITE_TRANSIENT);
      }
      else if constexpr (std::is_same_v<U, std::string_view>)
      {
        rc = sqlite3_bind_text(stmt,
                               index,
                               value.data(),
                               static_cast<int>(value.size()),
                               SQLITE_TRANSIENT);
      }
      else if constexpr (std::is_same_v<U, const char *> || std::is_same_v<U, char *>)
      {
        if (value == nullptr)
        {
          rc = sqlite3_bind_null(stmt, index);
        }
        else
        {
          rc = sqlite3_bind_text(stmt, index, value, -1, SQLITE_TRANSIENT);
        }
      }
      else if constexpr (is_c_string_array_v<U>)
      {
        rc = sqlite3_bind_text(stmt, index, value, -1, SQLITE_TRANSIENT);
      }
      else if constexpr (is_optional_v<U>)
      {
        if (value.has_value())
        {
          bind_value(stmt, index, *value);
          return;
        }

        rc = sqlite3_bind_null(stmt, index);
      }
      else
      {
        static_assert(always_false_v<U>,
                      "sqlitepp::bind_value does not support this type");
      }

      if (rc != SQLITE_OK)
      {
        throw_stmt_error(stmt, "sqlitepp::bind failed");
      }
    }

    template <typename T>
    inline T column_value(sqlite3_stmt *stmt, int index)
    {
      using U = remove_cvref_t<T>;

      if constexpr (is_optional_v<U>)
      {
        if (sqlite3_column_type(stmt, index) == SQLITE_NULL)
        {
          return std::nullopt;
        }

        using Inner = optional_inner_t<U>;
        return column_value<Inner>(stmt, index);
      }
      else if constexpr (std::is_same_v<U, bool>)
      {
        return sqlite3_column_int(stmt, index) != 0;
      }
      else if constexpr (std::is_integral_v<U> && sizeof(U) <= sizeof(int) &&
                         !std::is_same_v<U, bool>)
      {
        return static_cast<U>(sqlite3_column_int(stmt, index));
      }
      else if constexpr (std::is_integral_v<U> && sizeof(U) > sizeof(int))
      {
        return static_cast<U>(sqlite3_column_int64(stmt, index));
      }
      else if constexpr (std::is_floating_point_v<U>)
      {
        return static_cast<U>(sqlite3_column_double(stmt, index));
      }
      else if constexpr (std::is_same_v<U, std::string>)
      {
        const unsigned char *text = sqlite3_column_text(stmt, index);
        const int length = sqlite3_column_bytes(stmt, index);

        if (text == nullptr || length <= 0)
        {
          return {};
        }

        return std::string(reinterpret_cast<const char *>(text),
                           static_cast<std::size_t>(length));
      }
      else
      {
        static_assert(always_false_v<U>,
                      "sqlitepp::column_value does not support this type");
      }
    }

    template <typename... Ts, std::size_t... Is>
    inline row_result_t<Ts...> read_row_impl(sqlite3_stmt *stmt,
                                             std::index_sequence<Is...>)
    {
      if constexpr (sizeof...(Ts) == 1)
      {
        using T = std::tuple_element_t<0, std::tuple<Ts...>>;
        return column_value<T>(stmt, 0);
      }
      else
      {
        return std::tuple<Ts...>{column_value<Ts>(stmt, static_cast<int>(Is))...};
      }
    }

    template <typename... Ts>
    inline row_result_t<Ts...> read_row(sqlite3_stmt *stmt)
    {
      return read_row_impl<Ts...>(stmt, std::index_sequence_for<Ts...>{});
    }

  } // namespace detail

  /**
   * @brief RAII wrapper around sqlite3 database handle.
   */
  class Database
  {
  public:
    /**
     * @brief Open a database file.
     *
     * Use ":memory:" for an in-memory database.
     *
     * @throws sqlitepp::Error on failure.
     */
    explicit Database(const std::string &path)
    {
      const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;

      if (sqlite3_open_v2(path.c_str(), &db_, flags, nullptr) != SQLITE_OK)
      {
        std::string message =
            db_ ? sqlite3_errmsg(db_) : "unable to allocate SQLite handle";

        if (db_ != nullptr)
        {
          sqlite3_close(db_);
          db_ = nullptr;
        }

        throw Error("sqlitepp::Database open failed: " + message);
      }

      sqlite3_extended_result_codes(db_, 1);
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
     * @brief Execute a SQL statement with optional bound parameters.
     *
     * Intended for:
     * - CREATE
     * - INSERT
     * - UPDATE
     * - DELETE
     * - PRAGMA
     */
    template <typename... Args>
    void run(const std::string &sql, Args &&...args);

    /**
     * @brief Return the first column of the first row.
     *
     * Throws if the query returns no row.
     */
    template <typename T, typename... Args>
    T value(const std::string &sql, Args &&...args);

    /**
     * @brief Return the first row as a single value or tuple.
     */
    template <typename... Ts, typename... Args>
    detail::row_result_t<Ts...> one(const std::string &sql, Args &&...args);

    /**
     * @brief Return all rows as a vector of values or tuples.
     */
    template <typename... Ts, typename... Args>
    std::vector<detail::row_result_t<Ts...>> all(const std::string &sql,
                                                 Args &&...args);

    /**
     * @brief Execute a function inside a transaction.
     *
     * Commits on success and rolls back on exception.
     */
    template <typename Fn>
    void transaction(Fn &&fn)
    {
      run("BEGIN TRANSACTION;");

      try
      {
        std::forward<Fn>(fn)();
        run("COMMIT;");
      }
      catch (...)
      {
        try
        {
          run("ROLLBACK;");
        }
        catch (...)
        {
        }

        throw;
      }
    }

    /**
     * @brief Return the ROWID of the most recent successful INSERT.
     */
    std::int64_t last_insert_rowid() const noexcept
    {
      return static_cast<std::int64_t>(sqlite3_last_insert_rowid(db_));
    }

    /**
     * @brief Access the native sqlite3 handle.
     */
    sqlite3 *native_handle() const noexcept
    {
      return db_;
    }

    /**
     * @brief Prepare a reusable SQL statement.
     *
     * This is the performance-oriented API for repeated execution.
     */
    PreparedStatement prepare(const std::string &sql);

  private:
    void close() noexcept
    {
      if (db_ != nullptr)
      {
        sqlite3_close(db_);
        db_ = nullptr;
      }
    }

    sqlite3 *db_{nullptr};
  };

  /**
   * @brief RAII wrapper for a prepared SQLite statement.
   *
   * This is the lower-level reusable API.
   * Most users should start with Database::run, value, one, and all.
   */
  class PreparedStatement
  {
  public:
    /**
     * @brief Prepare a SQL statement for the given database.
     */
    PreparedStatement(Database &db, const std::string &sql)
        : db_(db.native_handle())
    {
      if (sqlite3_prepare_v2(db_,
                             sql.c_str(),
                             static_cast<int>(sql.size()),
                             &stmt_,
                             nullptr) != SQLITE_OK)
      {
        detail::throw_db_error(db_, "sqlitepp::PreparedStatement prepare failed");
      }
    }

    PreparedStatement(const PreparedStatement &) = delete;
    PreparedStatement &operator=(const PreparedStatement &) = delete;

    PreparedStatement(PreparedStatement &&other) noexcept
        : db_(other.db_), stmt_(other.stmt_)
    {
      other.db_ = nullptr;
      other.stmt_ = nullptr;
    }

    PreparedStatement &operator=(PreparedStatement &&other) noexcept
    {
      if (this != &other)
      {
        finalize();
        db_ = other.db_;
        stmt_ = other.stmt_;
        other.db_ = nullptr;
        other.stmt_ = nullptr;
      }

      return *this;
    }

    ~PreparedStatement()
    {
      finalize();
    }

    /**
     * @brief Bind all parameters at once.
     */
    template <typename... Args>
    void bind(Args &&...args)
    {
      reset();

      int index = 1;
      (detail::bind_value(stmt_, index++, std::forward<Args>(args)), ...);
    }

    /**
     * @brief Execute the statement with optional bound parameters.
     *
     * Good for repeated INSERT / UPDATE / DELETE operations.
     */
    template <typename... Args>
    void run(Args &&...args)
    {
      bind(std::forward<Args>(args)...);

      for (;;)
      {
        const int rc = sqlite3_step(stmt_);

        if (rc == SQLITE_DONE)
        {
          break;
        }

        if (rc == SQLITE_ROW)
        {
          continue;
        }

        detail::throw_stmt_error(stmt_, "sqlitepp::PreparedStatement::run failed");
      }

      reset();
    }

    /**
     * @brief Step the statement once.
     *
     * @return true if a row is available, false if finished.
     */
    bool step()
    {
      const int rc = sqlite3_step(stmt_);

      if (rc == SQLITE_ROW)
      {
        return true;
      }

      if (rc == SQLITE_DONE)
      {
        return false;
      }

      detail::throw_stmt_error(stmt_, "sqlitepp::PreparedStatement::step failed");
      return false;
    }

    /**
     * @brief Reset the statement so it can be reused.
     */
    void reset()
    {
      if (stmt_ != nullptr)
      {
        sqlite3_reset(stmt_);
        sqlite3_clear_bindings(stmt_);
      }
    }

    /**
     * @brief Read a single column from the current row.
     */
    template <typename T>
    T get(int index) const
    {
      return detail::column_value<T>(stmt_, index);
    }

    /**
     * @brief Read the current row as a single value or tuple.
     */
    template <typename... Ts>
    detail::row_result_t<Ts...> row() const
    {
      static_assert(sizeof...(Ts) > 0,
                    "sqlitepp::PreparedStatement::row requires at least one type");

      return detail::read_row<Ts...>(stmt_);
    }

    /**
     * @brief Access the native sqlite3_stmt handle.
     */
    sqlite3_stmt *native_handle() const noexcept
    {
      return stmt_;
    }

  private:
    void finalize() noexcept
    {
      if (stmt_ != nullptr)
      {
        sqlite3_finalize(stmt_);
        stmt_ = nullptr;
      }
    }

    sqlite3 *db_{nullptr};
    sqlite3_stmt *stmt_{nullptr};
  };

  template <typename... Args>
  inline void Database::run(const std::string &sql, Args &&...args)
  {
    auto stmt = prepare(sql);
    stmt.run(std::forward<Args>(args)...);
  }

  template <typename T, typename... Args>
  inline T Database::value(const std::string &sql, Args &&...args)
  {
    auto stmt = prepare(sql);
    stmt.bind(std::forward<Args>(args)...);

    if (!stmt.step())
    {
      throw Error("sqlitepp::Database::value failed: query returned no row");
    }

    T result = stmt.template get<T>(0);
    stmt.reset();
    return result;
  }

  template <typename... Ts, typename... Args>
  inline detail::row_result_t<Ts...>
  Database::one(const std::string &sql, Args &&...args)
  {
    static_assert(sizeof...(Ts) > 0,
                  "sqlitepp::Database::one requires at least one result type");

    auto stmt = prepare(sql);
    stmt.bind(std::forward<Args>(args)...);

    if (!stmt.step())
    {
      throw Error("sqlitepp::Database::one failed: query returned no row");
    }

    auto result = stmt.template row<Ts...>();
    stmt.reset();
    return result;
  }

  template <typename... Ts, typename... Args>
  inline std::vector<detail::row_result_t<Ts...>>
  Database::all(const std::string &sql, Args &&...args)
  {
    static_assert(sizeof...(Ts) > 0,
                  "sqlitepp::Database::all requires at least one result type");

    auto stmt = prepare(sql);
    stmt.bind(std::forward<Args>(args)...);

    std::vector<detail::row_result_t<Ts...>> rows;

    while (stmt.step())
    {
      rows.push_back(stmt.template row<Ts...>());
    }

    stmt.reset();
    return rows;
  }

  inline PreparedStatement Database::prepare(const std::string &sql)
  {
    return PreparedStatement(*this, sql);
  }

} // namespace sqlitepp
