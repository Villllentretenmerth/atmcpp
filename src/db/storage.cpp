#include "db/storage.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

Storage::Storage(const std::string& connectionUrl) : conn(connectionUrl) {}

void Storage::initSchema(const std::string& schemaPath) {
    std::ifstream file(schemaPath);
    if (!file) {
        throw std::runtime_error("Не найден файл схемы: " + schemaPath);
    }
    std::stringstream ss;
    ss << file.rdbuf();            

    pqxx::work tx(conn);
    tx.exec(ss.str());         
    tx.commit();
}