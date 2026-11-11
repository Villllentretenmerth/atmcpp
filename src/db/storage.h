#pragma once

#include <string>
#include <pqxx/pqxx>

class Storage {
    pqxx::connection conn;
public:
    Storage(const std::string& connectionUrl);

   void initSchema(const std::string& schemaPath);
};