
#include "config_manager.h"
#include <fstream>
#include <iostream>

ConfigManager::ConfigManager() {
    // Initialize with default values
    dbConfig.host = "localhost";
    dbConfig.port = 3306;
    dbConfig.username = "root";
    dbConfig.password = "";
    dbConfig.database = "test";
    dbConfig.socketPath = "";
    dbConfig.maxConnections = 10;
    dbConfig.dataDir = "/var/lib/mysql";
    dbConfig.logDir = "/var/log/mysql";
    dbConfig.enableSSL = false;
}

bool ConfigManager::loadConfig(const std::string& configFile) {
    std::ifstream file(configFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open config file: " << configFile << std::endl;
        return false;
    }
    
    try {
        file >> config;
        parseJsonToConfig();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error parsing config file: " << e.what() << std::endl;
        return false;
    }
}

bool ConfigManager::saveConfig(const std::string& configFile) {
    configToJson();
    
    std::ofstream file(configFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create config file: " << configFile << std::endl;
        return false;
    }
    
    try {
        file << config.dump(4);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error writing config file: " << e.what() << std::endl;
        return false;
    }
}

DatabaseConfig ConfigManager::getDatabaseConfig() const {
    return dbConfig;
}

void ConfigManager::setDatabaseConfig(const DatabaseConfig& config) {
    dbConfig = config;
    configToJson();
}

nlohmann::json ConfigManager::getFullConfig() const {
    return config;
}

void ConfigManager::setFullConfig(const nlohmann::json& newConfig) {
    config = newConfig;
    parseJsonToConfig();
}

void ConfigManager::parseJsonToConfig() {
    if (config.contains("database")) {
        auto db = config["database"];
        dbConfig.host = db.value("host", "localhost");
        dbConfig.port = db.value("port", 3306);
        dbConfig.username = db.value("username", "root");
        dbConfig.password = db.value("password", "");
        dbConfig.database = db.value("database", "test");
        dbConfig.socketPath = db.value("socketPath", "");
        dbConfig.maxConnections = db.value("maxConnections", 10);
        dbConfig.dataDir = db.value("dataDir", "/var/lib/mysql");
        dbConfig.logDir = db.value("logDir", "/var/log/mysql");
        dbConfig.enableSSL = db.value("enableSSL", false);
    }
}

void ConfigManager::configToJson() {
    config["database"] = {
        {"host", dbConfig.host},
        {"port", dbConfig.port},
        {"username", dbConfig.username},
        {"password", dbConfig.password},
        {"database", dbConfig.database},
        {"socketPath", dbConfig.socketPath},
        {"maxConnections", dbConfig.maxConnections},
        {"dataDir", dbConfig.dataDir},
        {"logDir", dbConfig.logDir},
        {"enableSSL", dbConfig.enableSSL}
    };
}
