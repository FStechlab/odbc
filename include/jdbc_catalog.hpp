#pragma once

#include "jdbc_bridge.hpp"
#include "sparcdb_odbc.hpp"
#include <string>
#include <vector>

namespace com {
namespace datasparc {

class JDBCCatalog {
public:
    JDBCCatalog(JDBCBridge* bridge);
    
    // Execute SQLTables using JDBC DatabaseMetaData.getTables()
    SQLRETURN GetTables(SQLHSTMT statement_handle, 
                       const std::string& catalog_name,
                       const std::string& schema_name, 
                       const std::string& table_name,
                       const std::string& table_type);
                       
    // Execute SQLColumns using JDBC DatabaseMetaData.getColumns()
    SQLRETURN GetColumns(SQLHSTMT statement_handle,
                        const std::string& catalog_name,
                        const std::string& schema_name,
                        const std::string& table_name, 
                        const std::string& column_name);
                        
    // Execute schema discovery using JDBC DatabaseMetaData.getSchemas()
    SQLRETURN GetSchemas(SQLHSTMT statement_handle);
    
    // Get table types
    SQLRETURN GetTableTypes(SQLHSTMT statement_handle);

private:
    JDBCBridge* jdbc_bridge_;
    
    // Helper to convert JDBC ResultSet to ODBC result format
    SQLRETURN ConvertJDBCResultToODBC(SQLHSTMT statement_handle, 
                                     const std::vector<std::string>& column_names,
                                     const std::vector<std::vector<std::string>>& rows);
                                     
    // Helper to execute special ODBC catalog queries
    SQLRETURN ExecuteCatalogQuery(SQLHSTMT statement_handle, const std::string& sql);
};

} // namespace datasparc  
} // namespace com