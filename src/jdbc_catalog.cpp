#include "jdbc_catalog.hpp"
#include "odbc_utils.hpp"
#include "statement_functions.hpp"
#include "jdbc_statement.hpp"
#include "handle_functions.hpp"
#include "debug_segv.hpp"
#include <sstream>

namespace com {
namespace datasparc {

JDBCCatalog::JDBCCatalog(JDBCBridge* bridge) : jdbc_bridge_(bridge) {
}

SQLRETURN JDBCCatalog::GetTables(SQLHSTMT statement_handle, 
                                const std::string& catalog_name,
                                const std::string& schema_name, 
                                const std::string& table_name,
                                const std::string& table_type) {
    if (!jdbc_bridge_ || !jdbc_bridge_->IsConnected()) {
        sparcdb::OdbcHandleStmt *hstmt = nullptr;
        if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLTables",
                                              "JDBC bridge not connected", sparcdb::SQLStateType::ST_08003,
                                              hstmt->dbc->GetDataSourceName());
        }
        return SQL_ERROR;
    }
    
    // Handle special ODBC catalog enumeration only when other filters are empty
    if ((catalog_name == SQL_ALL_CATALOGS || catalog_name == "%") &&
        schema_name.empty() && table_name.empty() &&
        (table_type.empty() || table_type == "%" || table_type == "'%'") ) {
        // Use DatabaseMetaData.getCatalogs() to enumerate all catalogs at server level
        if (!jdbc_bridge_->GetCatalogs()) {
            sparcdb::OdbcHandleStmt *hstmt = nullptr;
            if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
                return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLTables",
                                                  "JDBC getCatalogs failed", sparcdb::SQLStateType::ST_HY000,
                                                  hstmt->dbc->GetDataSourceName());
            }
            return SQL_ERROR;
        }

        std::vector<std::string> column_names = {"TABLE_CAT", "TABLE_SCHEM", "TABLE_NAME", "TABLE_TYPE", "REMARKS"};
        std::vector<std::vector<std::string>> rows;
        while (jdbc_bridge_->NextRow()) {
            std::string cat = jdbc_bridge_->GetColumnValue(1); // TABLE_CAT
            rows.push_back({cat, "", "", "", ""});
        }
        return ConvertJDBCResultToODBC(statement_handle, column_names, rows);
    }
    
    // Handle schema enumeration (allow both SQL_ALL_SCHEMAS and "%" marker)
    if ((schema_name == SQL_ALL_SCHEMAS || schema_name == "%") && table_name.empty()) {
        // Enumerate schemas via JDBC metadata and synthesize SQLTables-shaped rows (5 cols)
        // logging removed
        if (!jdbc_bridge_->GetSchemas(catalog_name)) {
            sparcdb::OdbcHandleStmt *hstmt = nullptr;
            if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
                return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLTables",
                                                   "JDBC getSchemas failed", sparcdb::SQLStateType::ST_HY000,
                                                   hstmt->dbc->GetDataSourceName());
            }
            return SQL_ERROR;
        }

        std::vector<std::string> column_names = {"TABLE_CAT", "TABLE_SCHEM", "TABLE_NAME", "TABLE_TYPE", "REMARKS"};
        std::vector<std::vector<std::string>> rows;

        size_t count = 0;
        while (jdbc_bridge_->NextRow()) {
            // JDBC getSchemas(): col1=TABLE_SCHEM, col2=TABLE_CATALOG
            std::string schem = jdbc_bridge_->GetColumnValue(1);
            std::string cat   = jdbc_bridge_->GetColumnValue(2);
            if (!catalog_name.empty() && catalog_name != SQL_ALL_CATALOGS && catalog_name != "%") {
                if (cat != catalog_name) {
                    continue;
                }
            }
            rows.push_back({cat, schem, "", "", ""});
            ++count;
        }
        // logging removed
        return ConvertJDBCResultToODBC(statement_handle, column_names, rows);
    }
    
    if (table_name == SQL_ALL_TABLE_TYPES && catalog_name.empty() && schema_name.empty()) {
        return GetTableTypes(statement_handle);
    }
    
    // If no specific catalog is provided, enumerate across all catalogs to avoid driver-side
    // errors on some backends when catalog is null with types filter
    if (catalog_name.empty() || catalog_name == SQL_ALL_CATALOGS || catalog_name == "%" || catalog_name == "'%'") {
        // Enumerate catalogs
        if (!jdbc_bridge_->GetCatalogs()) {
            sparcdb::OdbcHandleStmt *hstmt = nullptr;
            if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
                return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLTables",
                                                  "JDBC getCatalogs failed (for table enumeration)", sparcdb::SQLStateType::ST_HY000,
                                                  hstmt->dbc->GetDataSourceName());
            }
            return SQL_ERROR;
        }

        // Snapshot catalog names BEFORE calling getTables (bridge holds only one ResultSet at a time)
        std::vector<std::string> catalogs;
        while (jdbc_bridge_->NextRow()) {
            catalogs.push_back(jdbc_bridge_->GetColumnValue(1));
        }

        std::vector<std::string> column_names = {"TABLE_CAT", "TABLE_SCHEM", "TABLE_NAME", "TABLE_TYPE", "REMARKS"};
        std::vector<std::vector<std::string>> rows;

        for (const auto &cat : catalogs) {
            if (!jdbc_bridge_->GetTables(cat, schema_name, table_name, table_type)) {
                // Skip this catalog on error
                continue;
            }
            bool any_rows = false;
            while (jdbc_bridge_->NextRow()) {
                any_rows = true;
                std::string out_cat   = jdbc_bridge_->GetColumnValue(1);
                std::string out_schem = jdbc_bridge_->GetColumnValue(2);
                std::string out_table = jdbc_bridge_->GetColumnValue(3);
                std::string out_type  = jdbc_bridge_->GetColumnValue(4);
                std::string out_rem   = jdbc_bridge_->GetColumnValue(5);
                rows.push_back({out_cat, out_schem, out_table, out_type, out_rem});
            }
            if (!any_rows) {
                // Retry with null types to broaden results for drivers that do not match our type tokens
                if (!jdbc_bridge_->GetTables(cat, schema_name, table_name, std::string())) {
                    continue;
                }
                while (jdbc_bridge_->NextRow()) {
                    std::string out_cat   = jdbc_bridge_->GetColumnValue(1);
                    std::string out_schem = jdbc_bridge_->GetColumnValue(2);
                    std::string out_table = jdbc_bridge_->GetColumnValue(3);
                    std::string out_type  = jdbc_bridge_->GetColumnValue(4);
                    std::string out_rem   = jdbc_bridge_->GetColumnValue(5);
                    rows.push_back({out_cat, out_schem, out_table, out_type, out_rem});
                }
            }
        }
        return ConvertJDBCResultToODBC(statement_handle, column_names, rows);
    }

    // General table enumeration: use DatabaseMetaData.getTables directly and adopt the result
    if (!jdbc_bridge_->GetTables(catalog_name, schema_name, table_name, table_type)) {
        sparcdb::OdbcHandleStmt *hstmt = nullptr;
        if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLTables",
                                              "JDBC getTables failed", sparcdb::SQLStateType::ST_HY000,
                                              hstmt->dbc->GetDataSourceName());
        }
        return SQL_ERROR;
    }
    // Adopt JDBC table metadata result directly
    com::datasparc::JDBCStatement jdbc_stmt(jdbc_bridge_);
    return jdbc_stmt.AdoptCurrentResult(statement_handle);
}

SQLRETURN JDBCCatalog::GetColumns(SQLHSTMT statement_handle,
                                 const std::string& catalog_name,
                                 const std::string& schema_name,
                                 const std::string& table_name, 
                                 const std::string& column_name) {
    if (!jdbc_bridge_ || !jdbc_bridge_->IsConnected()) {
        sparcdb::OdbcHandleStmt *hstmt = nullptr;
        if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColumns",
                                              "JDBC bridge not connected", sparcdb::SQLStateType::ST_08003,
                                              hstmt->dbc->GetDataSourceName());
        }
        return SQL_ERROR;
    }
    
    // Use JDBC to get columns
    if (!jdbc_bridge_->GetColumns(schema_name, table_name)) {
        sparcdb::OdbcHandleStmt *hstmt = nullptr;
        if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColumns",
                                              "JDBC getColumns failed", sparcdb::SQLStateType::ST_HY000,
                                              hstmt->dbc->GetDataSourceName());
        }
        return SQL_ERROR;
    }
    // Adopt JDBC column metadata result directly
    JDBCStatement jdbc_stmt(jdbc_bridge_);
    return jdbc_stmt.AdoptCurrentResult(statement_handle);
}

SQLRETURN JDBCCatalog::GetSchemas(SQLHSTMT statement_handle) {
    if (!jdbc_bridge_ || !jdbc_bridge_->IsConnected()) {
        sparcdb::OdbcHandleStmt *hstmt = nullptr;
        if (sparcdb::ConvertHSTMT(statement_handle, hstmt) == SQL_SUCCESS && hstmt) {
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLTables",
                                              "JDBC bridge not connected", sparcdb::SQLStateType::ST_08003,
                                              hstmt->dbc->GetDataSourceName());
        }
        return SQL_ERROR;
    }
    
    // Use INFORMATION_SCHEMA to synthesize the expected SQLTables-shaped result set for schemas
    {
        std::ostringstream sql;
        sql << "SELECT DISTINCT "
            << "TABLE_CATALOG AS TABLE_CAT, "
            << "TABLE_SCHEMA AS TABLE_SCHEM, "
            << "CAST(NULL AS VARCHAR(1)) AS TABLE_NAME, "
            << "CAST(NULL AS VARCHAR(1)) AS TABLE_TYPE, "
            << "CAST(NULL AS VARCHAR(1)) AS REMARKS "
            << "FROM INFORMATION_SCHEMA.TABLES "
            << "ORDER BY TABLE_CAT, TABLE_SCHEM";
        com::datasparc::JDBCStatement jdbc_stmt(jdbc_bridge_);
        return jdbc_stmt.ExecuteDirect(statement_handle, sql.str());
    }
}

SQLRETURN JDBCCatalog::GetTableTypes(SQLHSTMT statement_handle) {
    // Return table types in SQLTables-shaped 5-column result
    com::datasparc::JDBCStatement jdbc_stmt(jdbc_bridge_);
    std::string sql =
        "SELECT CAST(NULL AS VARCHAR(1)) AS TABLE_CAT, "
        "CAST(NULL AS VARCHAR(1)) AS TABLE_SCHEM, "
        "CAST(NULL AS VARCHAR(1)) AS TABLE_NAME, "
        "TYPE AS TABLE_TYPE, "
        "CAST(NULL AS VARCHAR(1)) AS REMARKS "
        "FROM (VALUES('BASE TABLE'),('VIEW')) t(TYPE)";
    return jdbc_stmt.ExecuteDirect(statement_handle, sql);
}

SQLRETURN JDBCCatalog::ConvertJDBCResultToODBC(SQLHSTMT statement_handle, 
                                              const std::vector<std::string>& column_names,
                                              const std::vector<std::vector<std::string>>& rows) {
    // Build a SQL query that creates the result set and execute via JDBC
    std::ostringstream sql_query;
    sql_query << "SELECT ";

    for (size_t i = 0; i < column_names.size(); ++i) {
        if (i > 0) sql_query << ", ";
        sql_query << "CAST(NULL AS VARCHAR(1)) as \"" << column_names[i] << "\"";
    }

    sql_query << " WHERE 1=0"; // Empty result to establish column structure

    if (!rows.empty()) {
        sql_query << " UNION ALL ";

        for (size_t row_idx = 0; row_idx < rows.size(); ++row_idx) {
            if (row_idx > 0) sql_query << " UNION ALL ";
            sql_query << "SELECT ";

            const auto& row = rows[row_idx];
            for (size_t col_idx = 0; col_idx < row.size() && col_idx < column_names.size(); ++col_idx) {
                if (col_idx > 0) sql_query << ", ";
                if (row[col_idx].empty() || row[col_idx] == "NULL") {
                    sql_query << "NULL";
                } else {
                    sql_query << "'" << row[col_idx] << "'";
                }
            }
        }
    }

    com::datasparc::JDBCStatement jdbc_stmt(jdbc_bridge_);
    return jdbc_stmt.ExecuteDirect(statement_handle, sql_query.str());
}

SQLRETURN JDBCCatalog::ExecuteCatalogQuery(SQLHSTMT statement_handle, const std::string& sql) {
    return sparcdb::ExecDirectStmt(statement_handle, (SQLCHAR*)sql.c_str(), static_cast<SQLINTEGER>(sql.size()));
}

} // namespace datasparc
} // namespace com