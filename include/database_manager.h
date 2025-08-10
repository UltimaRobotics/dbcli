#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <string>
#include <vector>
#include <map>
#include <mysql.h>
#include <nlohmann/json.hpp>
#include "config_manager.h"
#include "ddl_parser.h"

class DatabaseManager {
public:
    DatabaseManager();
    ~DatabaseManager();

    bool connect(const std::string& host, int port, const std::string& user, 
                const std::string& password, const std::string& database = "", const std::string& socketPath = "");
    void disconnect();

    bool initializeDatabase(const std::string& ddlFile, const std::string& configFile);
    bool reconfigureDatabase(const std::string& ddlFile);

    bool executeQuery(const std::string& query);
    bool createTable(const std::string& tableName, const std::vector<std::string>& columns);
    bool alterTable(const std::string& tableName, const std::vector<std::string>& alterations);
    bool dropTable(const std::string& tableName);

    std::vector<std::string> getTableNames();
    std::vector<std::string> getTableColumns(const std::string& tableName);

private:
    MYSQL* connection;
    bool connected;

    bool tableExists(const std::string& tableName);
    bool columnExists(const std::string& tableName, const std::string& columnName);
    void logError(const std::string& message);
    bool createTableFromDefinition(const TableDefinition& table);
    std::vector<TableDefinition> getCurrentSchema();
    bool executeReconfigurationPlan(const ReconfigurationPlan& plan);
};

#endif // DATABASE_MANAGER_H