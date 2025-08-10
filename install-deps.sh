
#!/bin/bash

# install-dependencies.sh - Install and configure all dependencies for dbcli
# This script installs MySQL, development libraries, and configures services

set -e  # Exit on any error

echo "🚀 Installing dependencies for dbcli..."

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if running as root
check_root() {
    if [[ $EUID -eq 0 ]]; then
        print_warning "Running as root. Some operations may need to be adjusted."
    fi
}

# Detect OS
detect_os() {
    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        if [ -f /etc/debian_version ]; then
            OS="debian"
            print_status "Detected Debian/Ubuntu system"
        elif [ -f /etc/redhat-release ]; then
            OS="redhat"
            print_status "Detected Red Hat/CentOS/Fedora system"
        elif [ -f /etc/arch-release ]; then
            OS="arch"
            print_status "Detected Arch Linux system"
        else
            OS="unknown"
            print_warning "Unknown Linux distribution"
        fi
    elif [[ "$OSTYPE" == "darwin"* ]]; then
        OS="macos"
        print_status "Detected macOS system"
    else
        OS="unknown"
        print_error "Unsupported operating system: $OSTYPE"
        exit 1
    fi
}

# Install packages based on OS
install_packages() {
    print_status "Installing required packages..."
    
    case $OS in
        "debian")
            sudo apt-get update
            sudo apt-get install -y \
                mysql-server \
                libmysqlclient-dev \
                mysql-client \
                libssl-dev \
                libcrypto++-dev \
                cmake \
                build-essential \
                pkg-config \
                nlohmann-json3-dev \
                openssl \
                libcurl4-openssl-dev
            ;;
        "redhat")
            if command -v dnf &> /dev/null; then
                sudo dnf install -y \
                    mysql-server \
                    mysql-devel \
                    mysql \
                    openssl-devel \
                    cmake \
                    gcc-c++ \
                    pkgconfig \
                    json-devel \
                    openssl \
                    libcurl-devel
            else
                sudo yum install -y \
                    mysql-server \
                    mysql-devel \
                    mysql \
                    openssl-devel \
                    cmake \
                    gcc-c++ \
                    pkgconfig \
                    json-devel \
                    openssl \
                    libcurl-devel
            fi
            ;;
        "arch")
            sudo pacman -S --noconfirm \
                mysql \
                cmake \
                base-devel \
                openssl \
                nlohmann-json \
                curl
            ;;
        "macos")
            if ! command -v brew &> /dev/null; then
                print_error "Homebrew not found. Please install Homebrew first."
                exit 1
            fi
            brew install mysql cmake openssl nlohmann-json curl
            ;;
        *)
            print_error "Package installation not supported for this OS"
            exit 1
            ;;
    esac
    
    print_success "Packages installed successfully"
}

# Configure MySQL server
configure_mysql() {
    print_status "Configuring MySQL server..."
    
    case $OS in
        "debian"|"redhat"|"arch")
            # Start and enable MySQL service
            if command -v systemctl &> /dev/null; then
                sudo systemctl start mysql || sudo systemctl start mysqld
                sudo systemctl enable mysql || sudo systemctl enable mysqld
                print_success "MySQL service started and enabled"
            else
                print_warning "systemctl not found. Please start MySQL manually"
            fi
            
            # Secure MySQL installation (basic setup)
            print_status "Setting up MySQL root user..."
            
            # Try to connect without password first
            if mysql -u root -e "SELECT 1;" 2>/dev/null; then
                print_status "MySQL root user accessible without password"
                mysql -u root -e "
                    CREATE USER IF NOT EXISTS 'root'@'localhost' IDENTIFIED BY '';
                    GRANT ALL PRIVILEGES ON *.* TO 'root'@'localhost' WITH GRANT OPTION;
                    FLUSH PRIVILEGES;
                "
            else
                print_warning "MySQL root user may need password. Please run mysql_secure_installation manually if needed."
            fi
            ;;
        "macos")
            brew services start mysql
            print_success "MySQL service started"
            ;;
    esac
}

# Create MySQL configuration optimized for development
create_mysql_config() {
    print_status "Creating MySQL development configuration..."
    
    local mysql_conf_dir=""
    case $OS in
        "debian")
            mysql_conf_dir="/etc/mysql/mysql.conf.d"
            ;;
        "redhat"|"arch")
            mysql_conf_dir="/etc/my.cnf.d"
            ;;
        "macos")
            mysql_conf_dir="/usr/local/etc/my.cnf.d"
            mkdir -p "$mysql_conf_dir" 2>/dev/null || true
            ;;
    esac
    
    if [ -n "$mysql_conf_dir" ] && [ -d "$mysql_conf_dir" ]; then
        sudo tee "$mysql_conf_dir/dbcli-dev.cnf" > /dev/null <<EOF
[mysqld]
# dbcli development configuration
bind-address = 0.0.0.0
port = 3306
socket = /tmp/mysql.sock
max_connections = 100
key_buffer_size = 16M
max_allowed_packet = 64M
thread_stack = 192K
thread_cache_size = 8
query_cache_limit = 1M
query_cache_size = 16M
log_error = /var/log/mysql/error.log
slow_query_log = 1
slow_query_log_file = /var/log/mysql/slow.log
long_query_time = 2

[mysql]
default-character-set = utf8mb4

[client]
socket = /tmp/mysql.sock
port = 3306
default-character-set = utf8mb4
EOF
        print_success "MySQL configuration created"
    else
        print_warning "Could not create MySQL configuration file"
    fi
}

# Create necessary directories and set permissions
setup_directories() {
    print_status "Setting up directories and permissions..."
    
    # Create log directory
    sudo mkdir -p /var/log/mysql
    sudo chown mysql:mysql /var/log/mysql 2>/dev/null || true
    
    # Ensure socket directory exists
    sudo mkdir -p /tmp
    sudo chmod 1777 /tmp
    
    # Create MySQL data directory if it doesn't exist
    if [ ! -d "/var/lib/mysql" ]; then
        sudo mkdir -p /var/lib/mysql
        sudo chown mysql:mysql /var/lib/mysql 2>/dev/null || true
    fi
    
    print_success "Directories configured"
}

# Test database connection
test_connection() {
    print_status "Testing database connection..."
    
    # Wait a moment for MySQL to start
    sleep 3
    
    # Test connection
    if mysql -u root -e "SELECT 1;" 2>/dev/null; then
        print_success "Database connection test successful"
        
        # Create test database
        mysql -u root -e "CREATE DATABASE IF NOT EXISTS testdb;" 2>/dev/null || true
        print_success "Test database 'testdb' created"
    else
        print_warning "Database connection test failed. You may need to configure MySQL manually."
        print_status "Try running: sudo mysql_secure_installation"
    fi
}

# Build the project
build_project() {
    print_status "Building dbcli project..."
    
    if [ -f "CMakeLists.txt" ]; then
        mkdir -p build
        cd build
        
        # Configure with cmake
        cmake .. -DCMAKE_BUILD_TYPE=Release
        
        # Build
        make -j$(nproc) 2>/dev/null || make -j4 2>/dev/null || make
        
        cd ..
        print_success "dbcli built successfully"
    else
        print_warning "CMakeLists.txt not found. Please build manually."
    fi
}

# Create systemd service for MySQL (optional)
create_mysql_service() {
    if command -v systemctl &> /dev/null && [ "$OS" != "macos" ]; then
        print_status "Ensuring MySQL service is properly configured..."
        
        # Restart MySQL to apply new configuration
        sudo systemctl restart mysql 2>/dev/null || sudo systemctl restart mysqld 2>/dev/null || true
        
        # Check service status
        if systemctl is-active --quiet mysql || systemctl is-active --quiet mysqld; then
            print_success "MySQL service is running"
        else
            print_warning "MySQL service may not be running properly"
        fi
    fi
}

# Main installation process
main() {
    echo "==============================================="
    echo "    dbcli Dependencies Installation Script"
    echo "==============================================="
    echo
    
    check_root
    detect_os
    install_packages
    setup_directories
    create_mysql_config
    configure_mysql
    create_mysql_service
    test_connection
    build_project
    
    echo
    echo "==============================================="
    print_success "Installation completed!"
    echo "==============================================="
    echo
    print_status "Next steps:"
    echo "1. Test the installation:"
    echo "   ./build/dbcli init sample_schema.sql config.json"
    echo
    echo "2. Check MySQL service:"
    echo "   sudo systemctl status mysql"
    echo
    echo "3. Connect to MySQL manually to verify:"
    echo "   mysql -u root"
    echo
    echo "4. If you encounter issues, check MySQL logs:"
    echo "   sudo tail -f /var/log/mysql/error.log"
    echo
    print_warning "Note: If you're running on a different port or host,"
    print_warning "update your config.json file accordingly."
}

# Run the installation
main "$@"

