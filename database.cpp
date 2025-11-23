#include "database.h"
#include <iostream>

Database::Database() {
    conn = mysql_init(nullptr);
}

Database::~Database() {
    if (conn) mysql_close(conn);
}

bool Database::connect(const std::string &host, const std::string &user,
                       const std::string &pass, const std::string &dbname, unsigned int port) {
    if (!mysql_real_connect(conn, host.c_str(), user.c_str(), pass.c_str(),
                            dbname.c_str(), port, nullptr, 0)) {
        std::cerr << "MySQL connection failed: " << mysql_error(conn) << std::endl;
        return false;
    }
    return true;
}

bool Database::ensure_table() {
    const char *query = "CREATE TABLE IF NOT EXISTS kvstore ("
                        "k VARCHAR(255) PRIMARY KEY, "
                        "v TEXT)";
    if (mysql_query(conn, query)) {
        std::cerr << "Table creation failed: " << mysql_error(conn) << std::endl;
        return false;
    }
    return true;
}

bool Database::put(const std::string &key, const std::string &value) {
    std::string query = "REPLACE INTO kvstore (k, v) VALUES ('" + key + "', '" + value + "')";
    if (mysql_query(conn, query.c_str())) {
        std::cerr << "Insert failed: " << mysql_error(conn) << std::endl;
        return false;
    }
    return true;
}

std::optional<std::string> Database::get(const std::string &key) {
    std::string query = "SELECT v FROM kvstore WHERE k='" + key + "'";
    if (mysql_query(conn, query.c_str())) {
        std::cerr << "Select failed: " << mysql_error(conn) << std::endl;
        return std::nullopt;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return std::nullopt;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return std::nullopt;
    }
    std::string value = row[0];
    mysql_free_result(res);
    return value;
}

bool Database::del(const std::string &key) {
    std::string query = "DELETE FROM kvstore WHERE k='" + key + "'";
    if (mysql_query(conn, query.c_str())) {
        std::cerr << "Delete failed: " << mysql_error(conn) << std::endl;
        return false;
    }
    return true;
}
