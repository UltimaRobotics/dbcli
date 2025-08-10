
#ifndef DDL_PARSER_H
#define DDL_PARSER_H

#include <string>
#include <vector>
#include <map>

// Struct definitions
struct ColumnDefinition {
    std::string name;
    std::string type;
    bool nullable = true;
    bool primaryKey = false;
    bool autoIncrement = false;
    std::string defaultValue;
};

struct TableDefinition {
    std::string name;
    std::vector<ColumnDefinition> columns;
};

struct ReconfigurationPlan {
    std::vector<TableDefinition> tablesToCreate;
    std::vector<std::string> tablesToDrop;
    std::map<std::string, std::vector<ColumnDefinition>> columnsToAdd;
    std::map<std::string, std::vector<std::string>> columnsToDrop;
};

class DDLParser {
public:
    DDLParser();

    bool parseFile(const std::string& filePath);
    std::vector<TableDefinition> getTables() const;
    ReconfigurationPlan compareSchemas(const std::vector<TableDefinition>& currentSchema) const;

private:
    std::vector<TableDefinition> tables;

    std::vector<std::string> tokenize(const std::string& content);
    TableDefinition parseCreateTable(const std::vector<std::string>& tokens, size_t& index);
    ColumnDefinition parseColumnDefinition(const std::string& columnDef);
    std::string trim(const std::string& str);
};

#endif // DDL_PARSER_H
