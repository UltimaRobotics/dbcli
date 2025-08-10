
#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <string>
#include <nlohmann/json.hpp>

struct DatabaseConfig {
    std::string host;
    int port;
    std::string username;
    std::string password;
    std::string database;
    std::string socketPath;
    int maxConnections;
    std::string dataDir;
    std::string logDir;
    bool enableSSL;
};

class ConfigManager {
public:
    ConfigManager();
    
    bool loadConfig(const std::string& configFile);
    bool saveConfig(const std::string& configFile);
    
    DatabaseConfig getDatabaseConfig() const;
    void setDatabaseConfig(const DatabaseConfig& config);
    
    nlohmann::json getFullConfig() const;
    void setFullConfig(const nlohmann::json& newConfig);
    
private:
    nlohmann::json config;
    DatabaseConfig dbConfig;
    
    void parseJsonToConfig();
    void configToJson();
};

#endif // CONFIG_MANAGER_H
