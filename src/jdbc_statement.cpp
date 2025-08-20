#include "jdbc_statement.hpp"
#include "statement_functions.hpp"
#include "odbc_utils.hpp"
#include "handle_functions.hpp"
#include "debug_segv.hpp"
#include <sstream>
#include <fstream>
#include <sql.h>
#include <sqlext.h>

namespace com {
namespace datasparc {

JDBCStatement::JDBCStatement(JDBCBridge* bridge) : jdbc_bridge_(bridge) {
}

SQLRETURN JDBCStatement::ExecuteDirect(SQLHSTMT statement_handle, const std::string& sql) {
    // logging removed
    
    if (!jdbc_bridge_ || !jdbc_bridge_->IsConnected()) {
        // logging removed
        return SQL_ERROR;
    }
    
    // Execute query via JDBC
    if (!jdbc_bridge_->ExecuteQuery(sql)) {
        std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
        if (err.is_open()) {
            err << "JDBCStatement::ExecuteDirect: ExecuteQuery failed; sql=[" << sql
                << "], last_error=" << jdbc_bridge_->LastError() << std::endl;
        }
        return SQL_ERROR;
    }
    
    // logging removed
    
    // Convert JDBC result set to ODBC format
    SQLRETURN cr = CreateResultSetFromJDBC(statement_handle);
    if (!SQL_SUCCEEDED(cr)) {
        std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
        if (err.is_open()) {
            err << "JDBCStatement::ExecuteDirect: CreateResultSetFromJDBC failed for sql=[" << sql << "]" << std::endl;
        }
    }
    return cr;
}

SQLRETURN JDBCStatement::AdoptCurrentResult(SQLHSTMT statement_handle) {
    // logging removed
    if (!jdbc_bridge_ || !jdbc_bridge_->HasResults()) {
        // logging removed
        return SQL_ERROR;
    }
    // Only set up the ODBC stmt to read the existing JDBC result
    sparcdb::OdbcHandleStmt *hstmt = nullptr;
    SQLRETURN ret = sparcdb::ConvertHSTMT(statement_handle, hstmt);
    if (ret != SQL_SUCCESS) {
        return ret;
    }
    hstmt->open = true;
    int column_count = jdbc_bridge_->GetColumnCount();
    // logging removed
    hstmt->bound_cols.resize(column_count);
    return SQL_SUCCESS;
}

SQLRETURN JDBCStatement::Fetch(SQLHSTMT statement_handle) {
    // logging removed
    
    if (!jdbc_bridge_) {
        // logging removed
        return SQL_ERROR;
    }
    
    // logging removed
    
    // Move to next row in JDBC result set
    if (!jdbc_bridge_->NextRow()) {
        // logging removed
        return SQL_NO_DATA; // No more rows
    }
    
    // logging removed
    return SQL_SUCCESS;
}

SQLRETURN JDBCStatement::GetData(SQLHSTMT statement_handle, SQLUSMALLINT column_number, 
                                SQLSMALLINT target_type, SQLPOINTER target_value_ptr,
                                SQLLEN buffer_length, SQLLEN* string_length_ptr) {
    if (!jdbc_bridge_ || !jdbc_bridge_->HasResults()) {
        return SQL_ERROR;
    }
    
    // Get column value from JDBC (1-based indexing)
    std::string value = jdbc_bridge_->GetColumnValue(column_number);
    
    // Convert to requested ODBC type
    switch (target_type) {
        case SQL_C_CHAR: {
            if (target_value_ptr && buffer_length > 0) {
                size_t copy_len = std::min((size_t)(buffer_length - 1), value.length());
                memcpy(target_value_ptr, value.c_str(), copy_len);
                ((char*)target_value_ptr)[copy_len] = '\0';
                
                if (string_length_ptr) {
                    *string_length_ptr = (SQLLEN)value.length();
                }
                
                if (value.length() >= (size_t)buffer_length) {
                    return SQL_SUCCESS_WITH_INFO; // Data truncated
                }
            }
            break;
        }
        case SQL_C_WCHAR: {
            // Convert UTF-8 to UTF-16 for wide char
            // For now, basic ASCII conversion
            if (target_value_ptr && buffer_length > 0) {
                wchar_t* wbuf = (wchar_t*)target_value_ptr;
                size_t max_chars = (buffer_length / sizeof(wchar_t)) - 1;
                size_t copy_len = std::min(max_chars, value.length());
                
                for (size_t i = 0; i < copy_len; ++i) {
                    wbuf[i] = (wchar_t)value[i];
                }
                wbuf[copy_len] = L'\0';
                
                if (string_length_ptr) {
                    *string_length_ptr = (SQLLEN)(value.length() * sizeof(wchar_t));
                }
            }
            break;
        }
        case SQL_C_LONG:
        case SQL_C_SLONG: {
            if (target_value_ptr) {
                *(SQLINTEGER*)target_value_ptr = (SQLINTEGER)std::stoi(value);
                if (string_length_ptr) {
                    *string_length_ptr = sizeof(SQLINTEGER);
                }
            }
            break;
        }
        case SQL_C_DOUBLE: {
            if (target_value_ptr) {
                *(SQLDOUBLE*)target_value_ptr = (SQLDOUBLE)std::stod(value);
                if (string_length_ptr) {
                    *string_length_ptr = sizeof(SQLDOUBLE);
                }
            }
            break;
        }
        default:
            return SQL_ERROR;
    }
    
    return SQL_SUCCESS;
}

SQLRETURN JDBCStatement::CreateResultSetFromJDBC(SQLHSTMT statement_handle) {
    // logging removed
    
    if (!jdbc_bridge_) {
        // logging removed
        return SQL_ERROR;
    }
    
    // Get the ODBC statement handle
    // logging removed
    sparcdb::OdbcHandleStmt *hstmt = nullptr;
    SQLRETURN ret = sparcdb::ConvertHSTMT(statement_handle, hstmt);
    if (ret != SQL_SUCCESS) {
        // logging removed
        return ret;
    }
    
    // logging removed
    
    // Set up the statement to indicate it has results
    hstmt->open = true;
    
    // Get column count from JDBC
    int column_count = jdbc_bridge_->GetColumnCount();
    // logging removed
    hstmt->bound_cols.resize(column_count);
    
    // Create a simple result set structure without complex descriptor setup
    // Leave the cursor positioned BEFORE the first row per ODBC semantics.
    // logging removed
    return SQL_SUCCESS;
}

SQLRETURN JDBCStatement::ConvertJDBCToODBC(SQLHSTMT statement_handle) {
    // This would contain logic to convert JDBC ResultSet to ODBC format
    // For MVP, we're using a hybrid approach with SparcDB for structure
    // and JDBC for data
    return SQL_SUCCESS;
}

SQLSMALLINT JDBCStatement::MapJDBCTypeToODBC(int jdbc_type) {
    // Map JDBC SQL types to ODBC SQL types
    // These constants are from java.sql.Types
    switch (jdbc_type) {
        case 4:   // INTEGER
            return SQL_INTEGER;
        case 12:  // VARCHAR
            return SQL_VARCHAR;
        case 1:   // CHAR
            return SQL_CHAR;
        case 8:   // DOUBLE
            return SQL_DOUBLE;
        case 6:   // FLOAT
            return SQL_FLOAT;
        case 5:   // SMALLINT
            return SQL_SMALLINT;
        case -5:  // BIGINT
            return SQL_BIGINT;
        case 3:   // DECIMAL
            return SQL_DECIMAL;
        case 2:   // NUMERIC
            return SQL_NUMERIC;
        case 91:  // DATE
            return SQL_TYPE_DATE;
        case 92:  // TIME
            return SQL_TYPE_TIME;
        case 93:  // TIMESTAMP
            return SQL_TYPE_TIMESTAMP;
        case -1:  // LONGVARCHAR
            return SQL_LONGVARCHAR;
        case 16:  // BOOLEAN
            return SQL_BIT;
        default:
            return SQL_VARCHAR; // Default to VARCHAR for unknown types
    }
}

} // namespace datasparc
} // namespace com