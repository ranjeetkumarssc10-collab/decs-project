#ifndef DATABASE_H
#define DATABASE_H

#include <mysql/mysql.h>
#include <string>
#include <optional>

class Database {
public:
    Database();
    ~Database();
    bool connect(const std::string &host, const std::string &user,
             const std::string &pass, const std::string &dbname, unsigned int port);
    bool ensure_table();
    bool put(const std::string &key, const std::string &value);
    std::optional<std::string> get(const std::string &key);
    bool del(const std::string &key);

private:
    MYSQL *conn;
};

#endif
