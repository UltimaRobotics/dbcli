#include "ddl_parser.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

DDLParser::DDLParser() {}

bool DDLParser::parseFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open DDL file: " << filePath << std::endl;
        return false;
    }

    std::string content;
    std::string line;
    while (std::getline(file, line)) {
        content += line + " ";
    }

    auto tokens = tokenize(content);
    size_t index = 0;

    while (index < tokens.size()) {
        if (tokens[index] == "CREATE" && index + 1 < tokens.size() && tokens[index + 1] == "TABLE") {
            tables.push_back(parseCreateTable(tokens, index));
        } else {
            index++;
        }
    }

    return true;
}

std::vector<TableDefinition> DDLParser::getTables() const {
    return tables;
}

ReconfigurationPlan DDLParser::compareSchemas(const std::vector<TableDefinition>& currentSchema) const {
    ReconfigurationPlan plan;

    // Find tables to create (in new schema but not in current)
    for (const auto& newTable : tables) {
        bool found = false;
        for (const auto& currentTable : currentSchema) {
            if (newTable.name == currentTable.name) {
                found = true;
                break;
            }
        }
        if (!found) {
            plan.tablesToCreate.push_back(newTable);
        }
    }

    // Find tables to drop (in current schema but not in new)
    for (const auto& currentTable : currentSchema) {
        bool found = false;
        for (const auto& newTable : tables) {
            if (currentTable.name == newTable.name) {
                found = true;
                break;
            }
        }
        if (!found) {
            plan.tablesToDrop.push_back(currentTable.name);
        }
    }

    // Find tables to modify (compare columns)
    for (const auto& newTable : tables) {
        for (const auto& currentTable : currentSchema) {
            if (newTable.name == currentTable.name) {
                // Compare columns
                std::vector<ColumnDefinition> columnsToAdd;
                std::vector<std::string> columnsToDrop;

                // Find columns to add
                for (const auto& newCol : newTable.columns) {
                    bool found = false;
                    for (const auto& currentCol : currentTable.columns) {
                        if (newCol.name == currentCol.name) {
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        columnsToAdd.push_back(newCol);
                    }
                }

                // Find columns to drop
                for (const auto& currentCol : currentTable.columns) {
                    bool found = false;
                    for (const auto& newCol : newTable.columns) {
                        if (currentCol.name == newCol.name) {
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        columnsToDrop.push_back(currentCol.name);
                    }
                }

                if (!columnsToAdd.empty()) {
                    plan.columnsToAdd[newTable.name] = columnsToAdd;
                }
                if (!columnsToDrop.empty()) {
                    plan.columnsToDrop[newTable.name] = columnsToDrop;
                }

                break;
            }
        }
    }

    return plan;
}

std::string DDLParser::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> DDLParser::tokenize(const std::string& sql) {
    std::vector<std::string> tokens;
    std::istringstream iss(sql);
    std::string token;

    while (iss >> token) {
        // Remove common SQL punctuation
        std::string cleanToken;
        for (char c : token) {
            if (c != ',' && c != ';' && c != '(' && c != ')') {
                cleanToken += c;
            } else if (c == '(' || c == ')') {
                if (!cleanToken.empty()) {
                    tokens.push_back(cleanToken);
                    cleanToken.clear();
                }
                tokens.push_back(std::string(1, c));
            }
        }
        if (!cleanToken.empty()) {
            tokens.push_back(cleanToken);
        }
    }

    return tokens;
}

TableDefinition DDLParser::parseCreateTable(const std::vector<std::string>& tokens, size_t& index) {
    TableDefinition table;

    // Skip CREATE TABLE
    index += 2;

    if (index < tokens.size()) {
        table.name = tokens[index];
        index++;
    }

    // Skip opening parenthesis
    if (index < tokens.size() && tokens[index] == "(") {
        index++;
    }

    // Parse columns until closing parenthesis
    std::string columnDef;
    int parenDepth = 0;

    while (index < tokens.size()) {
        if (tokens[index] == "(") {
            parenDepth++;
            columnDef += tokens[index] + " ";
        } else if (tokens[index] == ")") {
            if (parenDepth == 0) {
                // End of table definition
                if (!columnDef.empty()) {
                    table.columns.push_back(parseColumnDefinition(trim(columnDef)));
                }
                break;
            } else {
                parenDepth--;
                columnDef += tokens[index] + " ";
            }
        } else if (tokens[index] == "," && parenDepth == 0) {
            // End of column definition
            if (!columnDef.empty()) {
                table.columns.push_back(parseColumnDefinition(trim(columnDef)));
                columnDef.clear();
            }
        } else {
            columnDef += tokens[index] + " ";
        }
        index++;
    }

    return table;
}

ColumnDefinition DDLParser::parseColumnDefinition(const std::string& columnDef) {
    ColumnDefinition col;
    std::istringstream iss(columnDef);
    std::string token;

    // First token is column name
    if (iss >> token) {
        col.name = token;
    }

    // Second token is column type
    if (iss >> token) {
        col.type = token;
    }

    // Parse remaining attributes
    col.nullable = true;
    col.primaryKey = false;
    col.autoIncrement = false;

    std::string remaining;
    while (iss >> token) {
        std::transform(token.begin(), token.end(), token.begin(), ::toupper);

        if (token == "NOT") {
            std::string next;
            if (iss >> next) {
                std::transform(next.begin(), next.end(), next.begin(), ::toupper);
                if (next == "NULL") {
                    col.nullable = false;
                }
            }
        } else if (token == "PRIMARY") {
            std::string next;
            if (iss >> next) {
                std::transform(next.begin(), next.end(), next.begin(), ::toupper);
                if (next == "KEY") {
                    col.primaryKey = true;
                }
            }
        } else if (token == "AUTO_INCREMENT") {
            col.autoIncrement = true;
        } else if (token == "DEFAULT") {
            if (iss >> token) {
                col.defaultValue = token;
            }
        }
    }

    return col;
}