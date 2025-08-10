
#include <iostream>
#include <string>
#include <vector>
#include "database_manager.h"
#include "config_manager.h"
#include "ddl_parser.h"
#include "ssh_generator.h"

void showHelp() {
    std::cout << "Database CLI Tool\n";
    std::cout << "Usage: dbcli <command> [options]\n\n";
    std::cout << "Commands:\n";
    std::cout << "  init <ddl_file> <config_file>  - Initialize database from DDL file\n";
    std::cout << "  reconfig <ddl_file>           - Reconfigure existing database\n";
    std::cout << "  query <sql>                   - Execute SQL query\n";
    std::cout << "  tables                        - List all tables\n";
    std::cout << "  describe <table>              - Describe table structure\n";
    std::cout << "  genkey <name> [size]          - Generate SSH key pair\n";
    std::cout << "  config <config_file>          - Load configuration\n";
    std::cout << "  help                          - Show this help\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        showHelp();
        return 1;
    }

    std::string command = argv[1];
    DatabaseManager dbManager;
    ConfigManager configManager;

    if (command == "help") {
        showHelp();
        return 0;
    }
    
    if (command == "genkey") {
        if (argc < 3) {
            std::cerr << "Error: Key name required\n";
            return 1;
        }
        
        std::string keyName = argv[2];
        int keySize = 2048;
        
        if (argc >= 4) {
            keySize = std::stoi(argv[3]);
        }
        
        SSHGenerator sshGen;
        if (sshGen.generateKeyPair(keyName, keySize)) {
            sshGen.savePrivateKey(keyName + "_private.pem");
            sshGen.savePublicKey(keyName + "_public.pem");
            std::cout << "SSH key pair generated successfully\n";
        } else {
            std::cerr << "Error: Failed to generate SSH key pair\n";
            return 1;
        }
        return 0;
    }

    if (command == "init") {
        if (argc < 4) {
            std::cerr << "Error: DDL file and config file required\n";
            return 1;
        }
        
        std::string ddlFile = argv[2];
        std::string configFile = argv[3];
        
        if (dbManager.initializeDatabase(ddlFile, configFile)) {
            std::cout << "Database initialized successfully\n";
        } else {
            std::cerr << "Error: Failed to initialize database\n";
            return 1;
        }
        return 0;
    }

    // Load config for database operations
    std::string configFile = "config.json";
    if (command == "config" && argc >= 3) {
        configFile = argv[2];
    }
    
    if (!configManager.loadConfig(configFile)) {
        std::cerr << "Error: Failed to load config file: " << configFile << "\n";
        return 1;
    }
    
    DatabaseConfig config = configManager.getDatabaseConfig();
    if (!dbManager.connect(config.host, config.port, config.username, config.password, config.database, config.socketPath)) {
        std::cerr << "Error: Failed to connect to database\n";
        return 1;
    }

    if (command == "reconfig") {
        if (argc < 3) {
            std::cerr << "Error: DDL file required\n";
            return 1;
        }
        
        std::string ddlFile = argv[2];
        if (dbManager.reconfigureDatabase(ddlFile)) {
            std::cout << "Database reconfigured successfully\n";
        } else {
            std::cerr << "Error: Failed to reconfigure database\n";
            return 1;
        }
    }
    else if (command == "query") {
        if (argc < 3) {
            std::cerr << "Error: SQL query required\n";
            return 1;
        }
        
        std::string sql = argv[2];
        if (dbManager.executeQuery(sql)) {
            std::cout << "Query executed successfully\n";
        } else {
            std::cerr << "Error: Failed to execute query\n";
            return 1;
        }
    }
    else if (command == "tables") {
        auto tables = dbManager.getTableNames();
        std::cout << "Tables:\n";
        for (const auto& table : tables) {
            std::cout << "  " << table << "\n";
        }
    }
    else if (command == "describe") {
        if (argc < 3) {
            std::cerr << "Error: Table name required\n";
            return 1;
        }
        
        std::string tableName = argv[2];
        auto columns = dbManager.getTableColumns(tableName);
        std::cout << "Columns in table " << tableName << ":\n";
        for (const auto& column : columns) {
            std::cout << "  " << column << "\n";
        }
    }
    else {
        std::cerr << "Error: Unknown command: " << command << "\n";
        showHelp();
        return 1;
    }

    return 0;
}
