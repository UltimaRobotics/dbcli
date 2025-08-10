#include "database_manager.h"
#include "config_manager.h"
#include "ddl_parser.h"
#include <iostream>
#include <fstream>
#include <algorithm>

DatabaseManager::DatabaseManager() : connection(nullptr), connected(false) {
    mysql_library_init(0, nullptr, nullptr);
}

DatabaseManager::~DatabaseManager() {
    disconnect();
    mysql_library_end();
}

bool DatabaseManager::connect(const std::string& host, int port, const std::string& user, 
                              const std::string& password, const std::string& database, const std::string& socketPath) {
    connection = mysql_init(nullptr);
    if (!connection) {
        logError("Failed to initialize MySQL connection");
        return false;
    }

    // Use socket path if provided
    const char* socket_path = socketPath.empty() ? nullptr : socketPath.c_str();

    if (!mysql_real_connect(connection, host.c_str(), user.c_str(), password.c_str(),
                           database.empty() ? nullptr : database.c_str(), port, socket_path, 0)) {
        logError("Failed to connect to MySQL: " + std::string(mysql_error(connection)));
        mysql_close(connection);
        connection = nullptr;
        return false;
    }

    connected = true;
    std::cout << "Connected to MySQL server at " << host << ":" << port << "\n";
    return true;
}

void DatabaseManager::disconnect() {
    if (connection) {
        mysql_close(connection);
        connection = nullptr;
        connected = false;
        std::cout << "Disconnected from MySQL server\n";
    }
}

bool DatabaseManager::initializeDatabase(const std::string& ddlFile, const std::string& configFile) {
    ConfigManager configManager;
    if (!configManager.loadConfig(configFile)) {
        return false;
    }

    DatabaseConfig config = configManager.getDatabaseConfig();

    // First connect without database to create it if needed
    if (!connect(config.host, config.port, config.username, config.password, "", config.socketPath)) {
        return false;
    }

    // Create database if it doesn't exist
    std::string createDbQuery = "CREATE DATABASE IF NOT EXISTS " + config.database;
    if (!executeQuery(createDbQuery)) {
        return false;
    }

    // Reconnect with the database selected
    disconnect();
    if (!connect(config.host, config.port, config.username, config.password, config.database, config.socketPath)) {
        return false;
    }

    DDLParser parser;
    if (!parser.parseFile(ddlFile)) {
        logError("Failed to parse DDL file: " + ddlFile);
        return false;
    }

    auto tables = parser.getTables();
    for (const auto& table : tables) {
        if (!createTableFromDefinition(table)) {
            return false;
        }
    }

    return true;
}

bool DatabaseManager::reconfigureDatabase(const std::string& ddlFile) {
    if (!connected) {
        logError("Not connected to database");
        return false;
    }

    DDLParser parser;
    if (!parser.parseFile(ddlFile)) {
        logError("Failed to parse DDL file: " + ddlFile);
        return false;
    }

    // Get current database schema
    std::vector<TableDefinition> currentSchema = getCurrentSchema();

    // Compare schemas and get reconfiguration plan
    auto plan = parser.compareSchemas(currentSchema);

    // Execute reconfiguration plan
    return executeReconfigurationPlan(plan);
}

bool DatabaseManager::executeQuery(const std::string& query) {
    if (!connected) {
        logError("Not connected to database");
        return false;
    }

    if (mysql_query(connection, query.c_str())) {
        logError("Query failed: " + query + " - " + std::string(mysql_error(connection)));
        return false;
    }

    // Free any result set
    MYSQL_RES* result = mysql_store_result(connection);
    if (result) {
        mysql_free_result(result);
    }

    return true;
}

bool DatabaseManager::createTable(const std::string& tableName, const std::vector<std::string>& columns) {
    std::string query = "CREATE TABLE " + tableName + " (";
    for (size_t i = 0; i < columns.size(); ++i) {
        query += columns[i];
        if (i < columns.size() - 1) {
            query += ", ";
        }
    }
    query += ")";

    return executeQuery(query);
}

bool DatabaseManager::alterTable(const std::string& tableName, const std::vector<std::string>& alterations) {
    for (const auto& alteration : alterations) {
        std::string query = "ALTER TABLE " + tableName + " " + alteration;
        if (!executeQuery(query)) {
            return false;
        }
    }
    return true;
}

bool DatabaseManager::dropTable(const std::string& tableName) {
    std::string query = "DROP TABLE " + tableName;
    return executeQuery(query);
}

std::vector<std::string> DatabaseManager::getTableNames() {
    std::vector<std::string> tables;

    if (!executeQuery("SHOW TABLES")) {
        return tables;
    }

    MYSQL_RES* result = mysql_store_result(connection);
    if (result) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(result))) {
            tables.push_back(row[0]);
        }
        mysql_free_result(result);
    }

    return tables;
}

std::vector<std::string> DatabaseManager::getTableColumns(const std::string& tableName) {
    std::vector<std::string> columns;

    std::string query = "DESCRIBE " + tableName;
    if (!executeQuery(query)) {
        return columns;
    }

    MYSQL_RES* result = mysql_store_result(connection);
    if (result) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(result))) {
            columns.push_back(row[0]); // Column name is first field
        }
        mysql_free_result(result);
    }

    return columns;
}

bool DatabaseManager::tableExists(const std::string& tableName) {
    auto tables = getTableNames();
    return std::find(tables.begin(), tables.end(), tableName) != tables.end();
}

bool DatabaseManager::columnExists(const std::string& tableName, const std::string& columnName) {
    auto columns = getTableColumns(tableName);
    return std::find(columns.begin(), columns.end(), columnName) != columns.end();
}

void DatabaseManager::logError(const std::string& message) {
    std::cerr << "DatabaseManager Error: " << message << "\n";
}

bool DatabaseManager::createTableFromDefinition(const TableDefinition& table) {
    std::string query = "CREATE TABLE " + table.name + " (";

    for (size_t i = 0; i < table.columns.size(); ++i) {
        const auto& col = table.columns[i];
        query += col.name + " " + col.type;

        if (!col.nullable) {
            query += " NOT NULL";
        }

        if (col.autoIncrement) {
            query += " AUTO_INCREMENT";
        }

        if (!col.defaultValue.empty()) {
            query += " DEFAULT " + col.defaultValue;
        }

        if (col.primaryKey) {
            query += " PRIMARY KEY";
        }

        if (i < table.columns.size() - 1) {
            query += ", ";
        }
    }

    query += ")";
    return executeQuery(query);
}

std::vector<TableDefinition> DatabaseManager::getCurrentSchema() {
    std::vector<TableDefinition> schema;

    auto tableNames = getTableNames();
    for (const auto& tableName : tableNames) {
        TableDefinition table;
        table.name = tableName;

        std::string query = "DESCRIBE " + tableName;
        if (!executeQuery(query)) {
            continue;
        }

        MYSQL_RES* result = mysql_store_result(connection);
        if (result) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result))) {
                ColumnDefinition col;
                col.name = row[0];
                col.type = row[1];
                col.nullable = (std::string(row[2]) == "YES");
                col.primaryKey = (std::string(row[3]) == "PRI");
                col.autoIncrement = (row[5] && std::string(row[5]).find("auto_increment") != std::string::npos);
                if (row[4]) {
                    col.defaultValue = row[4];
                }
                table.columns.push_back(col);
            }
            mysql_free_result(result);
        }

        schema.push_back(table);
    }

    return schema;
}

bool DatabaseManager::executeReconfigurationPlan(const ReconfigurationPlan& plan) {
    // Drop tables first
    for (const auto& tableName : plan.tablesToDrop) {
        if (!dropTable(tableName)) {
            return false;
        }
    }

    // Create new tables
    for (const auto& table : plan.tablesToCreate) {
        if (!createTableFromDefinition(table)) {
            return false;
        }
    }

    // Add columns
    for (const auto& tableColumns : plan.columnsToAdd) {
        const std::string& tableName = tableColumns.first;
        const std::vector<ColumnDefinition>& columns = tableColumns.second;

        std::vector<std::string> alterations;
        for (const auto& col : columns) {
            std::string alteration = "ADD COLUMN " + col.name + " " + col.type;
            if (!col.nullable) {
                alteration += " NOT NULL";
            }
            if (col.autoIncrement) {
                alteration += " AUTO_INCREMENT";
            }
            if (!col.defaultValue.empty()) {
                alteration += " DEFAULT " + col.defaultValue;
            }
            alterations.push_back(alteration);
        }

        if (!alterTable(tableName, alterations)) {
            return false;
        }
    }

    // Drop columns
    for (const auto& tableColumns : plan.columnsToDrop) {
        const std::string& tableName = tableColumns.first;
        const std::vector<std::string>& columns = tableColumns.second;

        std::vector<std::string> alterations;
        for (const auto& colName : columns) {
            alterations.push_back("DROP COLUMN " + colName);
        }

        if (!alterTable(tableName, alterations)) {
            return false;
        }
    }

    return true;
}