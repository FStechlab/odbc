#pragma once

#include "sparcdb_odbc.hpp"
#include "jdbc_bridge.hpp"
#include <string>

namespace com {
namespace datasparc {

class JDBCStatement {
public:
    JDBCStatement(JDBCBridge* bridge);
    
    // Execute SQL query using JDBC
    SQLRETURN ExecuteDirect(SQLHSTMT statement_handle, const std::string& sql);
    
    // Fetch next row of results
    SQLRETURN Fetch(SQLHSTMT statement_handle);
    
    // Get column data
    SQLRETURN GetData(SQLHSTMT statement_handle, SQLUSMALLINT column_number, 
                     SQLSMALLINT target_type, SQLPOINTER target_value_ptr,
                     SQLLEN buffer_length, SQLLEN* string_length_ptr);

    // Adopt the current JDBC result set (already prepared on the bridge)
    // and setup the ODBC statement to read from it without executing a new query
    SQLRETURN AdoptCurrentResult(SQLHSTMT statement_handle);

private:
    JDBCBridge* jdbc_bridge_;
    
    // Helper to convert JDBC data to ODBC format
    SQLRETURN ConvertJDBCToODBC(SQLHSTMT statement_handle);
    
    // Helper to map JDBC SQL types to ODBC SQL types
    SQLSMALLINT MapJDBCTypeToODBC(int jdbc_type);
    
    // Helper to create result set structure
    SQLRETURN CreateResultSetFromJDBC(SQLHSTMT statement_handle);
};

} // namespace datasparc
} // namespace com