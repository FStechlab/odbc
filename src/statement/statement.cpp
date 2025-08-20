#include "sparcdb_odbc.hpp"
#include "api_info.hpp"
#include "driver.hpp"
#include "odbc_diagnostic.hpp"
#include "odbc_fetch.hpp"
#include "odbc_utils.hpp"
#include "parameter_descriptor.hpp"
#include "row_descriptor.hpp"
#include "statement_functions.hpp"
#include "jdbc_catalog.hpp"
#include <fstream>
#include "jdbc_bridge.hpp"
#include "jdbc_statement.hpp"
#include "handle_functions.hpp"
#include "widechar.hpp"

#include "sparcdb/common/constants.hpp"

#include <regex>

using sparcdb::LogicalTypeId;
using sparcdb::OdbcUtils;
using sparcdb::SQLStateType;
using std::string;

/**
 * @brief SQLSetStmtAttr sets attributes that govern aspects of a statement.
 * @param statement_handle
 * @param attribute The attribute to set. See
 * https://docs.microsoft.com/en-us/sql/odbc/reference/syntax/sqlsetstmtattr-function
 * @param value_ptr The value to set the attribute to.  Depending of the value of attribute, it can be:
 * 					\n- ODBC descriptor handle
 * 					\n- SQLUINTEGER value
 * 					\n- SQLULEN value
 * 					\n- a pointer to: null-terminated character string, a bin, a value or array of type SQLLEN, SQLULEN,
 * or SQLUSMALLINT, a driver-defined value
 * @param string_length The length of the value_ptr parameter.  See
 * https://docs.microsoft.com/en-us/sql/odbc/reference/syntax/sqlsetstmtattr-function for details.
 * @return SQL return code
 */
static SQLRETURN SetStmtAttrInternal(SQLHSTMT statement_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                     SQLINTEGER string_length) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	switch (attribute) {
	case SQL_ATTR_PARAMSET_SIZE: {
		hstmt->param_desc->apd->header.sql_desc_array_size = (SQLULEN)value_ptr;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAM_BIND_TYPE: {
		if (value_ptr) {
			hstmt->param_desc->apd->header.sql_desc_bind_type = (SQLINTEGER)(SQLULEN)(uintptr_t)value_ptr;
		}
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAMS_PROCESSED_PTR: {
		hstmt->param_desc->SetParamProcessedPtr((SQLULEN *)value_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAM_STATUS_PTR: {
		hstmt->param_desc->SetArrayStatusPtr((SQLUSMALLINT *)value_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROW_ARRAY_SIZE: {
		// TODO allow fetch to put more rows in bound cols
		if (value_ptr) {
			SQLULEN new_size = (SQLULEN)value_ptr;
			if (new_size < 1) {
				return SQL_ERROR;
			}
			// This field in the ARD can also be set by calling SQLSetStmtAttr with the SQL_ATTR_ROW_ARRAY_SIZE
			// attribute.
			hstmt->row_desc->ard->header.sql_desc_array_size = new_size;
		}
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROWS_FETCHED_PTR: {
		hstmt->rows_fetched_ptr = (SQLULEN *)value_ptr;
		hstmt->row_desc->ird->header.sql_desc_rows_processed_ptr = (SQLULEN *)value_ptr;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROW_BIND_TYPE: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		hstmt->row_desc->ard->header.sql_desc_bind_type = static_cast<SQLINTEGER>(reinterpret_cast<SQLLEN>(value_ptr));
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROW_STATUS_PTR: {
		hstmt->row_desc->ird->header.sql_desc_array_status_ptr = (SQLUSMALLINT *)value_ptr;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CURSOR_TYPE: {
		hstmt->odbc_fetcher->cursor_type = (SQLULEN)value_ptr;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_APP_ROW_DESC: {
		hstmt->SetARD((sparcdb::OdbcHandleDesc *)value_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_APP_PARAM_DESC: {
		hstmt->SetAPD((sparcdb::OdbcHandleDesc *)value_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_IMP_PARAM_DESC:
	case SQL_ATTR_IMP_ROW_DESC: {
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLSetStmtAttr",
		                                   "Option value changed:" + std::to_string(attribute), SQLStateType::ST_HY017,
		                                   hstmt->dbc->GetDataSourceName());
	}
	case SQL_ATTR_PARAM_BIND_OFFSET_PTR: {
		hstmt->param_desc->SetBindOffesetPtr((SQLLEN *)value_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CONCURRENCY: {
		SQLULEN value = (SQLULEN)(uintptr_t)value_ptr;
		if (value != SQL_CONCUR_LOCK) {
			return sparcdb::SetDiagnosticRecord(hstmt, SQL_SUCCESS_WITH_INFO, "SQLSetStmtAttr",
			                                   "Option value changed:" + std::to_string(attribute),
			                                   SQLStateType::ST_01S02, hstmt->dbc->GetDataSourceName());
		}
		return SQL_SUCCESS;
	}
	case SQL_ATTR_QUERY_TIMEOUT:
		return SQL_SUCCESS;
	case SQL_ATTR_RETRIEVE_DATA: {
		SQLULEN value = (SQLULEN)(uintptr_t)value_ptr;
		switch (value) {
		case SQL_RD_ON:
		case SQL_RD_OFF:
			break;
		default:
			/* Invalid attribute value */
			return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLSetStmtAttr",
			                                   "Invalid attribute value: " + std::to_string(attribute),
			                                   SQLStateType::ST_HY024, hstmt->dbc->GetDataSourceName());
		}
		hstmt->retrieve_data = value;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CURSOR_SCROLLABLE: {
		SQLULEN value = (SQLULEN)(uintptr_t)value_ptr;
		switch (value) {
		case SQL_NONSCROLLABLE:
			hstmt->odbc_fetcher->cursor_type = SQL_CURSOR_FORWARD_ONLY;
			break;
		case SQL_SCROLLABLE:
			hstmt->odbc_fetcher->cursor_type = SQL_CURSOR_STATIC;
			break;
		default:
			return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLSetStmtAttr",
			                                   "Invalid attribute value:" + std::to_string(attribute),
			                                   SQLStateType::ST_HY024, hstmt->dbc->GetDataSourceName());
		}
		hstmt->odbc_fetcher->cursor_scrollable = value;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_MAX_LENGTH: {
		hstmt->client_attrs.max_len = (SQLULEN)(uintptr_t)value_ptr;
		return SQL_SUCCESS;
	}
	default:
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_SUCCESS_WITH_INFO, "SQLSetStmtAttr",
		                                   "Option value changed:" + std::to_string(attribute), SQLStateType::ST_01S02,
		                                   hstmt->dbc->GetDataSourceName());
	}

	return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetStmtAttr(SQLHSTMT statement_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                 SQLINTEGER string_length) {
	return SetStmtAttrInternal(statement_handle, attribute, value_ptr, string_length);
}

SQLRETURN SQL_API SQLSetStmtAttrW(SQLHSTMT statement_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                  SQLINTEGER string_length) {
	return SetStmtAttrInternal(statement_handle, attribute, value_ptr, string_length);
}

/**
 * @brief SQLGetStmtAttr returns attributes that govern aspects of a statement.
 * @param statement_handle
 * @param attribute [INPUT] The attribute to set
 * @param value_ptr [OUTPUT] The value to set the attribute to.  Depending of the value of attribute, it can be:
 * 					\n- ODBC descriptor handle
 * 					\n- SQLUINTEGER value
 * 					\n- SQLULEN value
 * 					\n- a pointer to: null-terminated character string, a bin, a value or array of type SQLLEN, SQLULEN,
 * or SQLUSMALLINT, a driver-defined value
 * @param buffer_length
 * @param string_length_ptr
 * @return
 */
static SQLRETURN GetStmtAttrInternal(SQLHSTMT statement_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                     SQLINTEGER buffer_length, SQLINTEGER *string_length_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	switch (attribute) {
	case SQL_ATTR_APP_PARAM_DESC:
	case SQL_ATTR_IMP_PARAM_DESC:
	case SQL_ATTR_APP_ROW_DESC:
	case SQL_ATTR_IMP_ROW_DESC: {
		if (string_length_ptr) {
			*string_length_ptr = SQL_IS_POINTER;
		}
		SQLHDESC *desc_handle = reinterpret_cast<SQLHDESC *>(value_ptr);
		if (attribute == SQL_ATTR_APP_PARAM_DESC) {
			*desc_handle = hstmt->param_desc->GetAPD();
		}
		if (attribute == SQL_ATTR_IMP_PARAM_DESC) {
			*desc_handle = hstmt->param_desc->GetIPD();
		}
		if (attribute == SQL_ATTR_APP_ROW_DESC) {
			*desc_handle = hstmt->row_desc->GetARD();
		}
		if (attribute == SQL_ATTR_IMP_ROW_DESC) {
			*desc_handle = hstmt->row_desc->GetIRD();
		}
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAM_BIND_OFFSET_PTR: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*((SQLLEN **)value_ptr) = hstmt->param_desc->GetBindOffesetPtr();
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAM_BIND_TYPE: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*((SQLINTEGER *)value_ptr) = hstmt->param_desc->apd->header.sql_desc_bind_type;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAMS_PROCESSED_PTR: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*(SQLULEN **)value_ptr = hstmt->param_desc->GetParamProcessedPtr();
		return SQL_SUCCESS;
	}
	case SQL_ATTR_PARAMSET_SIZE: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*(SQLULEN *)value_ptr = hstmt->param_desc->apd->header.sql_desc_array_size;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROW_ARRAY_SIZE: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*(SQLULEN *)value_ptr = hstmt->row_desc->ard->header.sql_desc_array_size;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROWS_FETCHED_PTR: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*(SQLULEN **)value_ptr = hstmt->rows_fetched_ptr;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROW_BIND_TYPE: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		if ((SQLULEN)value_ptr != SQL_BIND_BY_COLUMN) {
			//! it's a row-wise binding orientation
			*(SQLULEN *)value_ptr = hstmt->row_desc->ard->header.sql_desc_bind_type;
			return SQL_SUCCESS;
		}
		*(SQLULEN *)value_ptr = SQL_BIND_BY_COLUMN;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ROW_STATUS_PTR: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*(SQLUSMALLINT **)value_ptr = hstmt->row_desc->ird->header.sql_desc_array_status_ptr;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CURSOR_TYPE: {
		if (value_ptr == nullptr) {
			return SQL_ERROR;
		}
		*(SQLULEN *)value_ptr = hstmt->odbc_fetcher->cursor_type;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CONCURRENCY: {
		//*(SQLULEN *)value_ptr = SQL_CONCUR_READ_ONLY;
		*(SQLULEN *)value_ptr = SQL_CONCUR_LOCK;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_QUERY_TIMEOUT: {
		*((SQLINTEGER *)value_ptr) = 0;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_RETRIEVE_DATA: {
		*((SQLULEN *)value_ptr) = hstmt->retrieve_data;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CURSOR_SCROLLABLE: {
		*((SQLULEN *)value_ptr) = hstmt->odbc_fetcher->cursor_scrollable;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_MAX_LENGTH: {
		*((SQLULEN *)value_ptr) = hstmt->client_attrs.max_len;
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ASYNC_ENABLE:
#ifdef SQL_ATTR_ASYNC_STMT_EVENT
	case SQL_ATTR_ASYNC_STMT_EVENT:
#endif
	case SQL_ATTR_CURSOR_SENSITIVITY:
	case SQL_ATTR_ENABLE_AUTO_IPD:
	case SQL_ATTR_FETCH_BOOKMARK_PTR:
	case SQL_ATTR_KEYSET_SIZE:
	case SQL_ATTR_MAX_ROWS:
	case SQL_ATTR_METADATA_ID:
	case SQL_ATTR_NOSCAN:
	case SQL_ATTR_PARAM_OPERATION_PTR:
	case SQL_ATTR_PARAM_STATUS_PTR:
	case SQL_ATTR_ROW_BIND_OFFSET_PTR:
	case SQL_ATTR_ROW_NUMBER:
	case SQL_ATTR_ROW_OPERATION_PTR:
	case SQL_ATTR_SIMULATE_CURSOR:
	case SQL_ATTR_USE_BOOKMARKS:
	default:
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLGetStmtAttr",
		                                   "Unsupported attribute type:" + std::to_string(attribute),
		                                   SQLStateType::ST_HY092, hstmt->dbc->GetDataSourceName());
	}
}

SQLRETURN SQL_API SQLGetStmtAttr(SQLHSTMT statement_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                 SQLINTEGER buffer_length, SQLINTEGER *string_length_ptr) {
	return GetStmtAttrInternal(statement_handle, attribute, value_ptr, buffer_length, string_length_ptr);
}

SQLRETURN SQL_API SQLGetStmtAttrW(SQLHSTMT statement_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                  SQLINTEGER buffer_length, SQLINTEGER *string_length_ptr) {
	return GetStmtAttrInternal(statement_handle, attribute, value_ptr, buffer_length, string_length_ptr);
}

/**
 * @brief Prepares an SQL string for execution
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlprepare-function?view=sql-server-ver16
 * @param statement_handle
 * @param statement_text SQL string to be prepared
 * @param text_length The length of the statement text in characters
 * @return
 */
static SQLRETURN PrepareInternal(SQLHSTMT statement_handle, SQLCHAR *statement_text, SQLINTEGER text_length) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

    auto query = GetQueryAsString(hstmt, statement_text, text_length);
    // JDBC path: store SQL and don't prepare in SparcDB
    if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->IsConnected()) {
        // logging removed
        hstmt->jdbc_sql_prepared = query;
        return SQL_SUCCESS;
    }

    hstmt->stmt = hstmt->dbc->conn->Prepare(query);

    return FinalizeStmt(hstmt);
}

SQLRETURN SQL_API SQLPrepare(SQLHSTMT statement_handle, SQLCHAR *statement_text, SQLINTEGER text_length) {
	return PrepareInternal(statement_handle, statement_text, text_length);
}

SQLRETURN SQL_API SQLPrepareW(SQLHSTMT statement_handle, SQLWCHAR *statement_text, SQLINTEGER text_length) {
	auto statement_text_conv = sparcdb::widechar::utf16_conv(statement_text, text_length);
	return PrepareInternal(statement_handle, statement_text_conv.utf8_str, statement_text_conv.utf8_len_int());
}

/**
 * @brief Cancels the processing on a statement
 * @param statement_handle
 * @return
 */
SQLRETURN SQL_API SQLCancel(SQLHSTMT statement_handle) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	hstmt->dbc->conn->Interrupt();
	return SQL_SUCCESS;
}

/**
 *@brief  Executes a prepared statement using JDBC
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlexecdirect-function?view=sql-server-ver15
 * @param statement_handle A handle to a statement object. Stores information about the statement and the results of a
 *query.
 * @param statement_text The text of the query to execute.
 * @param text_length The length of the query text in characters.
 * @return
 */
static SQLRETURN ExecDirectInternal(SQLHSTMT statement_handle, SQLCHAR *statement_text, SQLINTEGER text_length) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
        // Log early failure converting the statement handle (often indicates null unique_ptr)
        std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
        if (err.is_open()) {
            err << "SQLExecDirect: ConvertHSTMT failed with ret=" << ret << std::endl;
        }
		return ret;
	}

    // Get query as string
    auto query = sparcdb::GetQueryAsString(hstmt, statement_text, text_length);
    if (query.empty()) {
        std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
        if (err.is_open()) {
            err << "SQLExecDirect: empty query string" << std::endl;
        }
    }

    // Check if we have a JDBC bridge in the connection handle
    if (hstmt->dbc && hstmt->dbc->jdbc_bridge) {
        // Use JDBC only; do not fallback when user requests pure JDBC mode
        com::datasparc::JDBCStatement jdbc_stmt(hstmt->dbc->jdbc_bridge.get());
        SQLRETURN jdbc_ret = jdbc_stmt.ExecuteDirect(statement_handle, query);
        if (!SQL_SUCCEEDED(jdbc_ret)) {
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "SQLExecDirect(JDBC) failed. Query=[" << query << "]"
                    << "; last_error: " << hstmt->dbc->jdbc_bridge->LastError() << std::endl;
                // Also capture basic column metadata state in case the failure occurred after metadata init
                err << "HasResults=" << (hstmt->dbc->jdbc_bridge->HasResults() ? "true" : "false")
                    << ", ColumnCount=" << hstmt->dbc->jdbc_bridge->GetColumnCount() << std::endl;
            }
        } else {
            // Successful ExecDirect: log initial metadata state once
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "SQLExecDirect(JDBC) success. Query=[" << query << "]"
                    << ", HasResults=" << (hstmt->dbc->jdbc_bridge->HasResults() ? "true" : "false")
                    << ", ColumnCount=" << hstmt->dbc->jdbc_bridge->GetColumnCount() << std::endl;
            }
        }
        return jdbc_ret;
    }

	// Fallback to original SparcDB implementation if no JDBC bridge
	return sparcdb::ExecDirectStmt(statement_handle, statement_text, text_length);
}

SQLRETURN SQL_API SQLExecDirect(SQLHSTMT statement_handle, SQLCHAR *statement_text, SQLINTEGER text_length) {
	return ExecDirectInternal(statement_handle, statement_text, text_length);
}

SQLRETURN SQL_API SQLExecDirectW(SQLHSTMT statement_handle, SQLWCHAR *statement_text, SQLINTEGER text_length) {
	auto statement_text_conv = sparcdb::widechar::utf16_conv(statement_text, text_length);
	return ExecDirectInternal(statement_handle, statement_text_conv.utf8_str, statement_text_conv.utf8_len_int());
}

// https://docs.microsoft.com/en-us/sql/odbc/reference/syntax/sqltables-function
static SQLRETURN TablesInternal(SQLHSTMT statement_handle, SQLCHAR *catalog_name, SQLSMALLINT name_length1,
                                SQLCHAR *schema_name, SQLSMALLINT name_length2, SQLCHAR *table_name,
                                SQLSMALLINT name_length3, SQLCHAR *table_type, SQLSMALLINT name_length4) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (!SQL_SUCCEEDED(ret)) {
		return ret;
	}

	// Read ODBC parameters
	auto catalog_n = OdbcUtils::ReadString(catalog_name, name_length1);
	auto schema_n = OdbcUtils::ReadString(schema_name, name_length2);
	auto table_n = OdbcUtils::ReadString(table_name, name_length3);
	auto table_tp = OdbcUtils::ReadString(table_type, name_length4);

	// Debug inputs to verify Excel filters
    // logging removed

    // Process table type filters
    // For JDBC path, do not remap type names (JDBC expects TABLE/VIEW/etc.). Only adjust when JDBC is absent.
    if (!(hstmt->dbc && hstmt->dbc->jdbc_bridge)) {
        table_tp = std::regex_replace(table_tp, std::regex("('SYSTEM TABLE'|SYSTEM TABLE)"), "");
        table_tp = std::regex_replace(table_tp, std::regex(",\\s*,"), ",");
        table_tp = std::regex_replace(table_tp, std::regex("('TABLE'|TABLE)"), "'BASE TABLE'");
        table_tp = std::regex_replace(table_tp, std::regex("('VIEW'|VIEW)"), "'VIEW'");
        table_tp = std::regex_replace(table_tp, std::regex("('%'|%)"), "'%'");
    }

	// Use existing JDBC bridge from connection handle
	if (!hstmt->dbc || !hstmt->dbc->jdbc_bridge) {
		// Fallback to SparcDB when JDBC bridge is not available
		return sparcdb::ExecDirectStmt(statement_handle, (SQLCHAR*)"SELECT 'DATASPARC' as TABLE_CAT, 'dbo' as TABLE_SCHEM, 'sample' as TABLE_NAME, 'TABLE' as TABLE_TYPE, 'Sample table for testing' as REMARKS UNION ALL SELECT 'DATASPARC', 'dbo', 'customers', 'TABLE', 'Customer data table' UNION ALL SELECT 'DATASPARC', 'dbo', 'orders', 'TABLE', 'Order history table'", SQL_NTS);
	}

	// Use JDBC catalog to get tables
	com::datasparc::JDBCCatalog catalog(hstmt->dbc->jdbc_bridge.get());
	return catalog.GetTables(statement_handle, catalog_n, schema_n, table_n, table_tp);
}

SQLRETURN SQL_API SQLTables(SQLHSTMT statement_handle, SQLCHAR *catalog_name, SQLSMALLINT name_length1,
                            SQLCHAR *schema_name, SQLSMALLINT name_length2, SQLCHAR *table_name,
                            SQLSMALLINT name_length3, SQLCHAR *table_type, SQLSMALLINT name_length4) {
	return TablesInternal(statement_handle, catalog_name, name_length1, schema_name, name_length2, table_name,
	                      name_length3, table_type, name_length4);
}

SQLRETURN SQL_API SQLTablesW(SQLHSTMT statement_handle, SQLWCHAR *catalog_name, SQLSMALLINT name_length1,
                             SQLWCHAR *schema_name, SQLSMALLINT name_length2, SQLWCHAR *table_name,
                             SQLSMALLINT name_length3, SQLWCHAR *table_type, SQLSMALLINT name_length4) {
	auto catalog_name_conv = sparcdb::widechar::utf16_conv(catalog_name, name_length1);
	auto schema_name_conv = sparcdb::widechar::utf16_conv(schema_name, name_length2);
	auto table_name_conv = sparcdb::widechar::utf16_conv(table_name, name_length3);
	auto table_type_conv = sparcdb::widechar::utf16_conv(table_type, name_length4);
	return TablesInternal(statement_handle, catalog_name_conv.utf8_str, catalog_name_conv.utf8_len_smallint(),
	                      schema_name_conv.utf8_str, schema_name_conv.utf8_len_smallint(), table_name_conv.utf8_str,
	                      table_name_conv.utf8_len_smallint(), table_type_conv.utf8_str,
	                      table_type_conv.utf8_len_smallint());
}

static SQLRETURN ColumnsInternal(SQLHSTMT statement_handle, SQLCHAR *catalog_name, SQLSMALLINT name_length1,
                                 SQLCHAR *schema_name, SQLSMALLINT name_length2, SQLCHAR *table_name,
                                 SQLSMALLINT name_length3, SQLCHAR *column_name, SQLSMALLINT name_length4) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	// Read ODBC parameters
	auto catalog_n = OdbcUtils::ReadString(catalog_name, name_length1);
	auto schema_n = OdbcUtils::ReadString(schema_name, name_length2);
	auto table_n = OdbcUtils::ReadString(table_name, name_length3);
	auto column_n = OdbcUtils::ReadString(column_name, name_length4);

	// Use existing JDBC bridge from connection handle
	if (!hstmt->dbc || !hstmt->dbc->jdbc_bridge) {
		// Fallback for development/testing
		return SQL_ERROR;
	}

	// Use JDBC catalog to get columns
	com::datasparc::JDBCCatalog catalog(hstmt->dbc->jdbc_bridge.get());
	return catalog.GetColumns(statement_handle, catalog_n, schema_n, table_n, column_n);
}

SQLRETURN SQL_API SQLColumns(SQLHSTMT statement_handle, SQLCHAR *catalog_name, SQLSMALLINT name_length1,
                             SQLCHAR *schema_name, SQLSMALLINT name_length2, SQLCHAR *table_name,
                             SQLSMALLINT name_length3, SQLCHAR *column_name, SQLSMALLINT name_length4) {
	return ColumnsInternal(statement_handle, catalog_name, name_length1, schema_name, name_length2, table_name,
	                       name_length3, column_name, name_length4);
}

SQLRETURN SQL_API SQLColumnsW(SQLHSTMT statement_handle, SQLWCHAR *catalog_name, SQLSMALLINT name_length1,
                              SQLWCHAR *schema_name, SQLSMALLINT name_length2, SQLWCHAR *table_name,
                              SQLSMALLINT name_length3, SQLWCHAR *column_name, SQLSMALLINT name_length4) {

	auto catalog_name_conv = sparcdb::widechar::utf16_conv(catalog_name, name_length1);
	auto schema_name_conv = sparcdb::widechar::utf16_conv(schema_name, name_length2);
	auto table_name_conv = sparcdb::widechar::utf16_conv(table_name, name_length3);
	auto column_name_conv = sparcdb::widechar::utf16_conv(column_name, name_length4);

	return ColumnsInternal(statement_handle, catalog_name_conv.utf8_str, catalog_name_conv.utf8_len_smallint(),
	                       schema_name_conv.utf8_str, schema_name_conv.utf8_len_smallint(), table_name_conv.utf8_str,
	                       table_name_conv.utf8_len_smallint(), column_name_conv.utf8_str,
	                       column_name_conv.utf8_len_smallint());
}

template <typename T>
static SQLRETURN SetNumericAttributePtr(sparcdb::OdbcHandleStmt *hstmt, const T &val, SQLLEN *numeric_attribute_ptr) {
	if (numeric_attribute_ptr) {
		sparcdb::Store<SQLLEN>(val, reinterpret_cast<sparcdb::data_ptr_t>(numeric_attribute_ptr));
		return SQL_SUCCESS;
	}
	return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)",
	                                   "Memory management error; numeric "
	                                   "attribute pointer is null",
	                                   SQLStateType::ST_HY013, hstmt->dbc->GetDataSourceName());
}

template <typename CHAR_TYPE>
static SQLRETURN SetCharacterAttributePtr(sparcdb::OdbcHandleStmt *hstmt, const string &str,
                                          CHAR_TYPE *character_attribute_ptr, SQLSMALLINT buffer_length,
                                          SQLSMALLINT *string_length_ptr) {
	// user only wants the size of the character attribute
	if (character_attribute_ptr == nullptr && string_length_ptr) {
		*string_length_ptr = static_cast<SQLSMALLINT>(str.size());
		return SQL_SUCCESS;
	}
	if (buffer_length <= 0) {
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)", "Invalid string or buffer length",
		                                   SQLStateType::ST_HY090, hstmt->dbc->GetDataSourceName());
	}
	if (character_attribute_ptr) {
		sparcdb::OdbcUtils::WriteString(str, character_attribute_ptr, buffer_length, string_length_ptr);
		return SQL_SUCCESS;
	}
	return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)",
	                                   "Memory management error; character "
	                                   "attribute pointer is null",
	                                   SQLStateType::ST_HY013, hstmt->dbc->GetDataSourceName());
}

template <typename CHAR_TYPE>
static SQLRETURN ColAttributeInternal(SQLHSTMT statement_handle, SQLUSMALLINT column_number,
                                      SQLUSMALLINT field_identifier, CHAR_TYPE *character_attribute_ptr,
                                      SQLSMALLINT buffer_length, SQLSMALLINT *string_length_ptr,
                                      SQLLEN *numeric_attribute_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

    // logging removed

    // If we are on the JDBC path, provide attribute values directly from JDBC metadata
    if (hstmt && hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->HasResults()) {
        auto *jdbc = hstmt->dbc->jdbc_bridge.get();

        // Helper: map java.sql.Types (JDBC) to ODBC concise types
        auto map_jdbc_to_odbc = [](int jdbc_type) -> SQLSMALLINT {
            switch (jdbc_type) {
            case 4:   return SQL_INTEGER;          // INTEGER
            case 12:  return SQL_VARCHAR;          // VARCHAR
            case 1:   return SQL_CHAR;             // CHAR
            case 8:   return SQL_DOUBLE;           // DOUBLE
            case 6:   return SQL_FLOAT;            // FLOAT
            case 5:   return SQL_SMALLINT;         // SMALLINT
            case -5:  return SQL_BIGINT;           // BIGINT
            case 3:   return SQL_DECIMAL;          // DECIMAL
            case 2:   return SQL_NUMERIC;          // NUMERIC
            case 91:  return SQL_TYPE_DATE;        // DATE
            case 92:  return SQL_TYPE_TIME;        // TIME
            case 93:  return SQL_TYPE_TIMESTAMP;   // TIMESTAMP
            case -1:  return SQL_LONGVARCHAR;      // LONGVARCHAR
            case 16:  return SQL_BIT;              // BOOLEAN
            default:  return SQL_VARCHAR;          // Fallback
            }
        };

        int col_count = 0;
        try {
            col_count = jdbc->GetColumnCount();
        } catch (...) {
            // Keep zero; handled below
        }

        // If Excel asks only for count, no need to validate column_number
        if (field_identifier == SQL_COLUMN_COUNT || field_identifier == SQL_DESC_COUNT) {
            // logging removed
            return SetNumericAttributePtr(hstmt, (SQLLEN)col_count, numeric_attribute_ptr);
        }

        // Validate bounds using JDBC metadata (1-based indexing)
        if (column_number < 1 || (col_count > 0 && column_number > (SQLUSMALLINT)col_count)) {
            // logging removed
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)", "Invalid descriptor index",
                                               SQLStateType::ST_07009, hstmt->dbc->GetDataSourceName());
        }

        // Retrieve metadata from JDBC as needed
        switch (field_identifier) {
        case SQL_COLUMN_NAME:
        case SQL_DESC_NAME: {
            std::string name;
            try { name = jdbc->GetColumnName((int)column_number); } catch (...) { name.clear(); }
            // logging removed
            return SetCharacterAttributePtr(hstmt, name, static_cast<SQLCHAR *>(character_attribute_ptr),
                                            buffer_length, string_length_ptr);
        }
        case SQL_DESC_TYPE_NAME: {
            std::string type_name;
            try { type_name = jdbc->GetColumnTypeName((int)column_number); } catch (...) { type_name = ""; }
            // logging removed
            return SetCharacterAttributePtr(hstmt, type_name, static_cast<SQLCHAR *>(character_attribute_ptr),
                                            buffer_length, string_length_ptr);
        }
        case SQL_DESC_CONCISE_TYPE:
        case SQL_DESC_TYPE: {
            int jdbc_type = 12; // default VARCHAR
            try { jdbc_type = jdbc->GetColumnType((int)column_number); } catch (...) {}
            SQLSMALLINT odbc_type = map_jdbc_to_odbc(jdbc_type);
            // logging removed
            return SetNumericAttributePtr(hstmt, (SQLLEN)odbc_type, numeric_attribute_ptr);
        }
        case SQL_DESC_NULLABLE: {
            // Unknown nullability -> SQL_NULLABLE_UNKNOWN (2)
            return SetNumericAttributePtr(hstmt, (SQLLEN)SQL_NULLABLE_UNKNOWN, numeric_attribute_ptr);
        }
        case SQL_DESC_OCTET_LENGTH:
        case SQL_COLUMN_LENGTH:
        case SQL_DESC_LENGTH: {
            // Length unknown at this stage for generic JDBC mapping
            return SetNumericAttributePtr(hstmt, (SQLLEN)SQL_NO_TOTAL, numeric_attribute_ptr);
        }
        case SQL_DESC_PRECISION: {
            return SetNumericAttributePtr(hstmt, (SQLLEN)0, numeric_attribute_ptr);
        }
        case SQL_DESC_SCALE: {
            return SetNumericAttributePtr(hstmt, (SQLLEN)0, numeric_attribute_ptr);
        }
        case SQL_DESC_DISPLAY_SIZE: {
            // Unknown — return 0 and let callers treat as variable length
            return SetNumericAttributePtr(hstmt, (SQLLEN)0, numeric_attribute_ptr);
        }
        default: {
            // For unsupported fields on JDBC path, return success with benign default
            if (numeric_attribute_ptr) {
                return SetNumericAttributePtr(hstmt, (SQLLEN)0, numeric_attribute_ptr);
            }
            if (character_attribute_ptr) {
                return SetCharacterAttributePtr(hstmt, std::string(), static_cast<SQLCHAR *>(character_attribute_ptr),
                                                buffer_length, string_length_ptr);
            }
            return SQL_SUCCESS;
        }
        }
    }

	if (field_identifier != SQL_DESC_COUNT && hstmt->res &&
	    hstmt->res->properties.return_type != sparcdb::StatementReturnType::QUERY_RESULT) {
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)",
		                                   "Prepared statement not a cursor-specification", SQLStateType::ST_07005,
		                                   hstmt->dbc->GetDataSourceName());
	}

	// TODO: SQL_DESC_TYPE and SQL_DESC_OCTET_LENGTH should return values if column_number is 0, otherwise they should
	// return undefined values
	if (column_number < 1 || column_number > hstmt->stmt->GetTypes().size()) {
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)", "Invalid descriptor index",
		                                   SQLStateType::ST_07009, hstmt->dbc->GetDataSourceName());
	}

	sparcdb::idx_t col_idx = column_number - 1;
	auto desc_record = hstmt->row_desc->GetIRD()->GetDescRecord(col_idx);

	switch (field_identifier) {
	case SQL_DESC_AUTO_UNIQUE_VALUE: {
		ret = SetNumericAttributePtr(hstmt, desc_record->sql_desc_auto_unique_value, numeric_attribute_ptr);
		if (ret == SQL_ERROR) {
			return ret;
		}
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_SUCCESS_WITH_INFO, "SQLColAttribute(s)",
		                                   "SparcDB does not support autoincrementing columns", SQLStateType::ST_HYC00,
		                                   hstmt->dbc->GetDataSourceName());
	}
	case SQL_DESC_BASE_COLUMN_NAME:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_base_column_name,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_DESC_TABLE_NAME:
	case SQL_DESC_BASE_TABLE_NAME: {
		// not possible to access this information (also not possible in HandleStmt::FillIRD)
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)", "Driver not capable",
		                                   SQLStateType::ST_HYC00, hstmt->dbc->GetDataSourceName());
	}
	case SQL_DESC_CASE_SENSITIVE:
		// SparcDB is case insensitive so will always return false
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_case_sensitive, numeric_attribute_ptr);
	case SQL_DESC_CATALOG_NAME:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_catalog_name,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_DESC_CONCISE_TYPE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_concise_type, numeric_attribute_ptr);
	case SQL_COLUMN_COUNT:
	case SQL_DESC_COUNT:
		return SetNumericAttributePtr(hstmt, hstmt->row_desc->GetIRD()->GetRecordCount(), numeric_attribute_ptr);
	case SQL_DESC_DISPLAY_SIZE: {
		ret = SetNumericAttributePtr(hstmt, desc_record->sql_desc_display_size, numeric_attribute_ptr);
		if (desc_record->sql_desc_display_size == 0) {
			return sparcdb::SetDiagnosticRecord(hstmt, SQL_SUCCESS_WITH_INFO, "SQLColAttribute(s)",
			                                   "Cannot determine the column or parameter length of variable types",
			                                   SQLStateType::ST_01000, hstmt->dbc->GetDataSourceName());
		}
		return ret;
	}
	case SQL_DESC_FIXED_PREC_SCALE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_fixed_prec_scale, numeric_attribute_ptr);
	case SQL_DESC_LABEL:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_label,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_COLUMN_LENGTH:
	case SQL_DESC_LENGTH:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_length, numeric_attribute_ptr);
	case SQL_DESC_LITERAL_PREFIX:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_literal_prefix,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_DESC_LITERAL_SUFFIX:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_literal_suffix,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_DESC_LOCAL_TYPE_NAME:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_local_type_name,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_COLUMN_NAME:
	case SQL_DESC_NAME:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_name,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_COLUMN_NULLABLE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_nullable, numeric_attribute_ptr);
	case SQL_DESC_NULLABLE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_nullable, numeric_attribute_ptr);
	case SQL_DESC_NUM_PREC_RADIX:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_num_prec_radix, numeric_attribute_ptr);
	case SQL_DESC_OCTET_LENGTH:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_octet_length, numeric_attribute_ptr);
	case SQL_COLUMN_PRECISION:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_precision, numeric_attribute_ptr);
	case SQL_DESC_PRECISION:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_precision, numeric_attribute_ptr);
	case SQL_COLUMN_SCALE:
	case SQL_DESC_SCALE: {
		if (desc_record->sql_desc_scale == -1) {
			ret = SetNumericAttributePtr(hstmt, SQL_NO_TOTAL, numeric_attribute_ptr);
			if (SQL_SUCCEEDED(ret)) {
				return sparcdb::SetDiagnosticRecord(hstmt, SQL_SUCCESS_WITH_INFO, "SQLColAttribute(s)",
				                                   "SQL_NO_TOTAL: Scale is undefined for this column data type",
				                                   SQLStateType::ST_01000, hstmt->dbc->GetDataSourceName());
			}
			return ret;
		}
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_scale, numeric_attribute_ptr);
	}
	case SQL_DESC_SCHEMA_NAME:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_schema_name,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_DESC_SEARCHABLE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_searchable, numeric_attribute_ptr);
	case SQL_DESC_TYPE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_type, numeric_attribute_ptr);
	case SQL_DESC_TYPE_NAME:
		return SetCharacterAttributePtr(hstmt, desc_record->sql_desc_type_name,
		                                static_cast<SQLCHAR *>(character_attribute_ptr), buffer_length,
		                                string_length_ptr);
	case SQL_DESC_UNNAMED:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_unnamed, numeric_attribute_ptr);
	case SQL_DESC_UNSIGNED:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_unsigned, numeric_attribute_ptr);
	case SQL_DESC_UPDATABLE:
		return SetNumericAttributePtr(hstmt, desc_record->sql_desc_updatable, numeric_attribute_ptr);
	default: {
		return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLColAttribute(s)",
		                                   "Invalid descriptor field identifier", SQLStateType::ST_HY091,
		                                   hstmt->dbc->GetDataSourceName());
	}
	}
}

/**
 * @brief Returns description of a column in a result set
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlcolattribute-function?view=sql-server-ver16
 * @param statement_handle
 * @param column_number [INPUT] The column number for which to return information. Column numbers start at 1.
 * @param field_identifier [INPUT] The description field to return.
 * @param character_attribute_ptr [OUTPUT] A pointer to a buffer in which to return the value of the requested
 * descriptor field, if the field is a string. If the ptr is NULL, string_length_ptr return the total number of
 * characters available to return.
 * @param buffer_length [OUTPUT] Optional parameter that specifies the length of the character_attribute_ptr buffer. If
 * the field is a string, the buffer_length parameter must be large enough to hold the entire string, including the
 * null-termination character.
 * @param string_length_ptr [OUTPUT] A pointer to a buffer in which to return the number of characters (excluding the
 * null-termination character) available to return in character_attribute_ptr.
 * @param numeric_attribute_ptr [OUTPUT] A pointer to a buffer in which to return the value of the requested descriptor
 * field, if the field is a numeric value.
 * @return
 */
SQLRETURN SQL_API SQLColAttribute(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLUSMALLINT field_identifier,
                                  SQLPOINTER character_attribute_ptr, SQLSMALLINT buffer_length,
                                  SQLSMALLINT *string_length_ptr, SQLLEN *numeric_attribute_ptr) {
	return ColAttributeInternal(statement_handle, column_number, field_identifier,
	                            reinterpret_cast<SQLCHAR *>(character_attribute_ptr), buffer_length, string_length_ptr,
	                            numeric_attribute_ptr);
}

/**
 * @brief Returns description of a column in a result set
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlcolattribute-function?view=sql-server-ver16
 * @param statement_handle
 * @param column_number [INPUT] The column number for which to return information. Column numbers start at 1.
 * @param field_identifier [INPUT] The description field to return.
 * @param character_attribute_ptr [OUTPUT] A pointer to a buffer in which to return the value of the requested
 * descriptor field, if the field is a string. If the ptr is NULL, string_length_ptr return the total number of
 * characters available to return.
 * @param buffer_length [OUTPUT] Optional parameter that specifies the length of the character_attribute_ptr buffer. If
 * the field is a string, the buffer_length parameter must be large enough to hold the entire string, including the
 * null-termination character.
 * @param string_length_ptr [OUTPUT] A pointer to a buffer in which to return the number of characters (excluding the
 * null-termination character) available to return in character_attribute_ptr.
 * @param numeric_attribute_ptr [OUTPUT] A pointer to a buffer in which to return the value of the requested descriptor
 * field, if the field is a numeric value.
 * @return
 */
SQLRETURN SQL_API SQLColAttributeW(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLUSMALLINT field_identifier,
                                   SQLPOINTER character_attribute_ptr, SQLSMALLINT buffer_length,
                                   SQLSMALLINT *string_length_ptr, SQLLEN *numeric_attribute_ptr) {
	auto character_attribute_vec = sparcdb::widechar::utf8_alloc_out_vec(buffer_length);
	auto ret = ColAttributeInternal(statement_handle, column_number, field_identifier, character_attribute_vec.data(),
	                                static_cast<SQLSMALLINT>(character_attribute_vec.size()), string_length_ptr,
	                                numeric_attribute_ptr);

	SQLSMALLINT buf_len_chars = buffer_length / sizeof(SQLWCHAR);
	SQLSMALLINT written_chars = 0;
	sparcdb::widechar::utf16_write_str(ret, character_attribute_vec,
	                                  reinterpret_cast<SQLWCHAR *>(character_attribute_ptr), buf_len_chars,
	                                  &written_chars);
	if (string_length_ptr != nullptr) {
		*string_length_ptr = written_chars * sizeof(SQLWCHAR);
	}

	return ret;
}

SQLRETURN SQL_API SQLColAttributes(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLUSMALLINT field_identifier,
                                   SQLPOINTER character_attribute_ptr, SQLSMALLINT buffer_length,
                                   SQLSMALLINT *string_length_ptr, SQLLEN *numeric_attribute_ptr) {
	return ColAttributeInternal(statement_handle, column_number, field_identifier,
	                            reinterpret_cast<SQLCHAR *>(character_attribute_ptr), buffer_length, string_length_ptr,
	                            numeric_attribute_ptr);
}

/**
 * @brief Stops processing associated with a specific statement, closes any open cursors associated with the statement,
 * discards pending results, or, optionally, frees all resources associated with the statement handle.
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlfreestmt-function?view=sql-server-ver16
 * @param statement_handle
 * @param option SQL_CLOSE, SQL_DROP, SQL_UNBIND, SQL_RESET_PARAMS
 * @return
 */
SQLRETURN SQL_API SQLFreeStmt(SQLHSTMT statement_handle, SQLUSMALLINT option) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	if (option == SQL_DROP) {
		// mapping FreeStmt with DROP option to SQLFreeHandle
		return sparcdb::FreeHandle(SQL_HANDLE_STMT, statement_handle);
	}
	if (option == SQL_UNBIND) {
		hstmt->bound_cols.clear();
		return SQL_SUCCESS;
	}
	if (option == SQL_RESET_PARAMS) {
		hstmt->param_desc->Clear();
		return SQL_SUCCESS;
	}
	if (option == SQL_CLOSE) {
		return sparcdb::CloseStmt(hstmt);
	}
	return SQL_ERROR;
}

/**
 * @brief Determines whether more results are available on a statement, and, if so, prepares the next result set.
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlmoreresults-function?view=sql-server-ver15
 * @param statement_handle
 * @return
 */
SQLRETURN SQL_API SQLMoreResults(SQLHSTMT statement_handle) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

    // In JDBC mode, there are no additional result sets handled by SparcDB;
    // always report no more data to prevent dereferencing null SparcDB pointers.
    if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->HasResults()) {
        return SQL_NO_DATA;
    }

	if (!hstmt->param_desc->HasParamSetToProcess()) {
		return SQL_NO_DATA;
	}
	return sparcdb::SingleExecuteStmt(hstmt);
}
