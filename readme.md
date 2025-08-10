
# Database CLI Tool (dbcli)

A powerful command-line interface tool for database management, DDL parsing, and SSH key generation. This tool provides comprehensive database operations including initialization, reconfiguration, and schema management with MySQL/MariaDB support.

## Features

### 🗄️ Database Management
- **Database Initialization**: Initialize databases from DDL files with configuration
- **Schema Reconfiguration**: Dynamically reconfigure existing databases with new DDL schemas
- **Query Execution**: Execute custom SQL queries directly from command line
- **Table Operations**: List tables, describe table structures, create/alter/drop tables
- **Schema Comparison**: Intelligent comparison between current and target database schemas

### 📝 DDL Parser
- **DDL File Parsing**: Parse CREATE TABLE statements from DDL files
- **Schema Analysis**: Extract table definitions, column specifications, and constraints
- **Migration Planning**: Generate reconfiguration plans for schema changes
- **Column Definition Support**: Handle data types, nullability, primary keys, auto-increment, and default values

### 🔐 SSH Key Generation
- **RSA Key Pair Generation**: Generate secure SSH key pairs with configurable key sizes
- **OpenSSL Integration**: Uses OpenSSL for cryptographic operations
- **Key Export**: Save private and public keys to PEM format files
- **Flexible Key Sizes**: Support for different RSA key sizes (default: 2048-bit)

### ⚙️ Configuration Management
- **JSON Configuration**: Manage database connections through JSON configuration files
- **Database Settings**: Configure host, port, credentials, SSL, connection limits
- **Flexible Config Loading**: Load configurations from custom file paths

## Project Structure

```
dbcli/
├── include/                 # Header files
│   ├── config_manager.h     # Configuration management
│   ├── database_manager.h   # Database operations
│   ├── ddl_parser.h         # DDL parsing and schema analysis
│   └── ssh_generator.h      # SSH key generation
├── src/                     # Source files
│   ├── config_manager.cpp   # Configuration implementation
│   ├── database_manager.cpp # Database operations implementation
│   ├── ddl_parser.cpp      # DDL parser implementation
│   ├── main.cpp            # Main CLI interface
│   └── ssh_generator.cpp   # SSH generator implementation
├── build/                   # Build directory (generated)
├── CMakeLists.txt          # CMake build configuration
└── README.md               # This file
```

## Dependencies

- **MySQL/MariaDB Client Library**: For database connectivity
- **OpenSSL**: For SSH key generation and cryptographic operations
- **nlohmann/json**: For JSON configuration parsing
- **CMake**: Build system
- **GCC**: C++ compiler

## Building the Project

### Prerequisites
Ensure you have the required dependencies installed:
```bash
# On Ubuntu/Debian
sudo apt-get update
sudo apt-get install build-essential cmake libmysqlclient-dev libssl-dev nlohmann-json3-dev

# On CentOS/RHEL/Fedora
sudo yum install gcc-c++ cmake mysql-devel openssl-devel nlohmann-json-devel
```

### Build Instructions
1. Create build directory:
```bash
mkdir -p build
cd build
```

2. Configure with CMake:
```bash
cmake ..
```

3. Compile:
```bash
make -j$(nproc)
```

The executable `dbcli` will be created in the build directory.

## Usage

### Command Syntax
```bash
./dbcli <command> [options]
```

### Available Commands

#### Database Initialization
Initialize a new database from DDL file:
```bash
./dbcli init <ddl_file> <config_file>
```
Example:
```bash
./dbcli init schema.sql config.json
```

#### Database Reconfiguration
Update existing database schema:
```bash
./dbcli reconfig <ddl_file>
```
Example:
```bash
./dbcli reconfig new_schema.sql
```

#### SQL Query Execution
Execute custom SQL queries:
```bash
./dbcli query "<sql_statement>"
```
Example:
```bash
./dbcli query "SELECT * FROM users LIMIT 10"
```

#### Table Operations
List all tables:
```bash
./dbcli tables
```

Describe table structure:
```bash
./dbcli describe <table_name>
```
Example:
```bash
./dbcli describe users
```

#### SSH Key Generation
Generate SSH key pair:
```bash
./dbcli genkey <key_name> [key_size]
```
Examples:
```bash
./dbcli genkey myserver          # Generate 2048-bit key pair
./dbcli genkey myserver 4096     # Generate 4096-bit key pair
```

#### Configuration Management
Load specific configuration file:
```bash
./dbcli config <config_file>
```

#### Help
Display help information:
```bash
./dbcli help
```

## Configuration File Format

Create a JSON configuration file (e.g., `config.json`) with the following structure:

```json
{
  "database": {
    "host": "localhost",
    "port": 3306,
    "username": "root",
    "password": "your_password",
    "database": "your_database",
    "socketPath": "/var/run/mysqld/mysqld.sock",
    "maxConnections": 10,
    "dataDir": "/var/lib/mysql",
    "logDir": "/var/log/mysql",
    "enableSSL": false
  }
}
```

### Configuration Parameters

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `host` | string | "localhost" | Database server hostname |
| `port` | integer | 3306 | Database server port |
| `username` | string | "root" | Database username |
| `password` | string | "" | Database password |
| `database` | string | "test" | Default database name |
| `socketPath` | string | "" | Unix socket path (optional) |
| `maxConnections` | integer | 10 | Maximum connection pool size |
| `dataDir` | string | "/var/lib/mysql" | MySQL data directory |
| `logDir` | string | "/var/log/mysql" | MySQL log directory |
| `enableSSL` | boolean | false | Enable SSL connections |

## DDL File Format

The tool supports standard SQL DDL syntax for CREATE TABLE statements:

```sql
CREATE TABLE users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) NOT NULL,
    email VARCHAR(100) UNIQUE,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    is_active BOOLEAN DEFAULT TRUE
);

CREATE TABLE posts (
    id INT AUTO_INCREMENT PRIMARY KEY,
    user_id INT,
    title VARCHAR(200) NOT NULL,
    content TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id)
);
```

### Supported Column Types
- Integer types: `INT`, `BIGINT`, `SMALLINT`, `TINYINT`
- String types: `VARCHAR(n)`, `CHAR(n)`, `TEXT`
- Decimal types: `DECIMAL(p,s)`, `FLOAT`, `DOUBLE`
- Date/Time types: `DATE`, `TIME`, `DATETIME`, `TIMESTAMP`
- Boolean type: `BOOLEAN`

### Supported Constraints
- `PRIMARY KEY`
- `NOT NULL`
- `UNIQUE`
- `AUTO_INCREMENT`
- `DEFAULT value`
- `FOREIGN KEY` references

## Examples

### Complete Workflow Example

1. **Create configuration file** (`config.json`):
```json
{
  "database": {
    "host": "localhost",
    "port": 3306,
    "username": "dbuser",
    "password": "dbpass",
    "database": "myapp"
  }
}
```

2. **Create DDL file** (`schema.sql`):
```sql
CREATE TABLE users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) NOT NULL UNIQUE,
    email VARCHAR(100) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

3. **Initialize database**:
```bash
./dbcli init schema.sql config.json
```

4. **List tables**:
```bash
./dbcli tables
```

5. **Describe table**:
```bash
./dbcli describe users
```

6. **Generate SSH keys**:
```bash
./dbcli genkey production_server 4096
```

## Error Handling

The tool provides comprehensive error handling with descriptive messages:

- **Connection Errors**: Clear messages for database connection failures
- **SQL Errors**: Detailed SQL error reporting with query context
- **File Errors**: Informative messages for file reading/writing issues
- **Parsing Errors**: Specific DDL parsing error locations and descriptions

## Development

### Adding New Features
1. Add header declarations in appropriate `include/*.h` files
2. Implement functionality in corresponding `src/*.cpp` files
3. Update `main.cpp` to handle new commands
4. Update this README with new features

### Testing
Test the tool with various DDL files and configurations to ensure robust operation.

## License

This project is open source. Please refer to the license file for detailed terms.

## Contributing

Contributions are welcome! Please ensure code follows the existing style and includes appropriate error handling.

## Support

For issues and questions:
1. Check the error messages for specific guidance
2. Verify configuration file format
3. Ensure all dependencies are properly installed
4. Review DDL file syntax for compliance

