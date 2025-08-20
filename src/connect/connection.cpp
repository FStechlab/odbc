#include "driver.hpp"
#include "sparcdb_odbc.hpp"
#include "api_info.hpp"
#include "odbc_diagnostic.hpp"
#include "odbc_utils.hpp"
#include "handle_functions.hpp"
#include "widechar.hpp"
#include <fstream>

#include "sparcdb/common/helper.hpp"

// From ODBC Spec (ODBCVER >= 0x0300 and ODBCVER >= 0x0400)
// https://github.com/microsoft/ODBC-Specification/blob/master/Windows/inc/sqlext.h
// Needed for use with Power Query SDK and Power BI
#define SQL_DTC_TRANSACTION_COST 1750
#define SQL_RETURN_ESCAPE_CLAUSE 180

// Set by MS Access (Jet engine)
#define VENDOR_MSJET 30002

using sparcdb::OdbcUtils;
using sparcdb::SQLStateType;
using std::ptrdiff_t;

template <typename CHAR_TYPE>
static SQLRETURN GetConnectAttrInternal(SQLHDBC connection_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                        SQLINTEGER buffer_length, SQLINTEGER *string_length_ptr) {
	sparcdb::OdbcHandleDbc *dbc = nullptr;
	SQLRETURN ret = ConvertConnection(connection_handle, dbc);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	switch (attribute) {
	case SQL_ATTR_AUTOCOMMIT: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER, SQLINTEGER>(dbc->autocommit, value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ACCESS_MODE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER, SQLINTEGER>(dbc->sql_attr_access_mode, value_ptr,
		                                                            string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_CURRENT_CATALOG: {
		sparcdb::OdbcUtils::WriteString(dbc->sql_attr_current_catalog, reinterpret_cast<CHAR_TYPE *>(value_ptr),
		                               buffer_length, string_length_ptr);
		return SQL_SUCCESS;
	}
#ifdef SQL_ATTR_ASYNC_DBC_EVENT
	case SQL_ATTR_ASYNC_DBC_EVENT:
#endif
	case SQL_ATTR_ASYNC_DBC_FUNCTIONS_ENABLE:
#ifdef SQL_ATTR_ASYNC_DBC_PCALLBACK
	case SQL_ATTR_ASYNC_DBC_PCALLBACK:
#endif
#ifdef SQL_ATTR_ASYNC_DBC_PCONTEXT
	case SQL_ATTR_ASYNC_DBC_PCONTEXT:
#endif
	case SQL_ATTR_ASYNC_ENABLE:
	case SQL_ATTR_AUTO_IPD:
	case SQL_ATTR_CONNECTION_DEAD:
	case SQL_ATTR_CONNECTION_TIMEOUT:
#ifdef SQL_ATTR_DBC_INFO_TOKEN
	case SQL_ATTR_DBC_INFO_TOKEN:
#endif
	case SQL_ATTR_ENLIST_IN_DTC:
	case SQL_ATTR_LOGIN_TIMEOUT:
	case SQL_ATTR_METADATA_ID:
	case SQL_ATTR_ODBC_CURSORS:
	case SQL_ATTR_PACKET_SIZE:
	case SQL_ATTR_QUIET_MODE:
	case SQL_ATTR_TRACE:
	case SQL_ATTR_TRACEFILE:
	case SQL_ATTR_TRANSLATE_LIB:
	case SQL_ATTR_TRANSLATE_OPTION:
		return SQL_NO_DATA;
	case SQL_ATTR_QUERY_TIMEOUT: {
		sparcdb::OdbcUtils::StoreWithLength<SQLINTEGER, SQLINTEGER>(0, value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ATTR_TXN_ISOLATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER, SQLINTEGER>(SQL_TXN_SERIALIZABLE, value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	default:
		return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLGetConnectAttr", "Attribute not supported.",
		                                   SQLStateType::ST_HY092, dbc->GetDataSourceName());
	}
}

SQLRETURN SQL_API SQLGetConnectAttr(SQLHDBC connection_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                    SQLINTEGER buffer_length, SQLINTEGER *string_length_ptr) {
	return GetConnectAttrInternal<SQLCHAR>(connection_handle, attribute, value_ptr, buffer_length, string_length_ptr);
}

SQLRETURN SQL_API SQLGetConnectAttrW(SQLHDBC connection_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                     SQLINTEGER buffer_length, SQLINTEGER *string_length_ptr) {
	return GetConnectAttrInternal<SQLWCHAR>(connection_handle, attribute, value_ptr, buffer_length, string_length_ptr);
}

static void SetCurrentCatalog(sparcdb::OdbcHandleDbc *dbc, SQLCHAR *value, SQLINTEGER length) {
	const char *val_chars = reinterpret_cast<char *>(value);
	std::size_t val_len = length != SQL_NTS ? static_cast<std::size_t>(length) : std::strlen(val_chars);
	dbc->sql_attr_current_catalog = std::string(val_chars, val_len);
}

static void SetCurrentCatalog(sparcdb::OdbcHandleDbc *dbc, SQLWCHAR *value, SQLINTEGER length) {
	auto value_conv = sparcdb::widechar::utf16_conv(value, length);
	dbc->sql_attr_current_catalog = value_conv.to_utf8_str();
}

/**
 * @brief Sets attribute for connection
 * @param connection_handle
 * @param attribute Attribute to set, for full list see:
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlsetconnectattr-function?view=sql-server-ver15#comments
 * @param value_ptr Value to set, depending on the attribute, could be either an unsigned integer or a pointer to a null
 * terminated string.
 * @param string_length Length of the string, if the attribute is a string, in bytes.  If the attribute is an integer,
 * this value is ignored.
 * @return SQL return code
 */
template <typename CHAR_TYPE>
static SQLRETURN SetConnectAttrInternal(SQLHDBC connection_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                        SQLINTEGER string_length) {
	// Enhanced debug logging for ALL SQLSetConnectAttr calls
    // logging removed
	
	// Handle SQL_ATTR_ACCESS_MODE at the top level for Excel compatibility
	if (attribute == SQL_ATTR_ACCESS_MODE) {
		sparcdb::OdbcHandleDbc *dbc = nullptr;
		SQLRETURN ret = ConvertConnection(connection_handle, dbc);
		if (ret != SQL_SUCCESS) {
			return ret;
		}
		
		auto access_mode = OdbcUtils::SQLPointerToSQLUInteger(value_ptr);
		
		// Debug logging for Excel compatibility - NEW DLL VERSION 2.59
        // logging removed
		
		// For Excel compatibility, accept any value and default to READ_WRITE
		dbc->sql_attr_access_mode = SQL_MODE_READ_WRITE;
		
        // logging removed
		
		// Always return SQL_SUCCESS for Excel compatibility - no warnings
		return SQL_SUCCESS;
	}
	
	// attributes before connection
	switch (attribute) {
	case SQL_ATTR_LOGIN_TIMEOUT:
	case SQL_ATTR_ODBC_CURSORS:
	case SQL_ATTR_PACKET_SIZE:
	case VENDOR_MSJET:
		return SQL_SUCCESS;
	default:
		break;
	}

	sparcdb::OdbcHandleDbc *dbc = nullptr;
	SQLRETURN ret = ConvertConnection(connection_handle, dbc);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

    switch (attribute) {
	case SQL_ATTR_AUTOCOMMIT:
        switch ((ptrdiff_t)value_ptr) {
        case (ptrdiff_t)SQL_AUTOCOMMIT_ON:
            dbc->autocommit = true;
            // In JDBC-only mode dbc->conn may be null; guard call
            if (dbc->conn) dbc->conn->SetAutoCommit(true);
            return SQL_SUCCESS;
        case (ptrdiff_t)SQL_AUTOCOMMIT_OFF:
            dbc->autocommit = false;
            if (dbc->conn) dbc->conn->SetAutoCommit(false);
            return SQL_SUCCESS;
        case SQL_ATTR_METADATA_ID: {
            if (value_ptr) {
                dbc->sql_attr_metadata_id = OdbcUtils::SQLPointerToSQLUInteger(value_ptr);
                return SQL_SUCCESS;
            }
        }
        default:
            return SQL_SUCCESS;
        }
#ifdef SQL_ATTR_ASYNC_DBC_EVENT
	case SQL_ATTR_ASYNC_DBC_EVENT:
#endif
	case SQL_ATTR_ASYNC_DBC_FUNCTIONS_ENABLE:
#ifdef SQL_ATTR_ASYNC_DBC_PCALLBACK
	case SQL_ATTR_ASYNC_DBC_PCALLBACK:
#endif
#ifdef SQL_ATTR_ASYNC_DBC_PCONTEXT
	case SQL_ATTR_ASYNC_DBC_PCONTEXT:
#endif
	case SQL_ATTR_ASYNC_ENABLE: {
		return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLSetConnectAttr",
		                                   "SparcDB does not support asynchronous events.", SQLStateType::ST_HY024,
		                                   dbc->GetDataSourceName());
	}
	case SQL_ATTR_AUTO_IPD:
	case SQL_ATTR_CONNECTION_DEAD: {
		return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLSetConnectAttr", "Read-only attribute.",
		                                   SQLStateType::ST_HY092, dbc->GetDataSourceName());
	}
	case SQL_ATTR_CONNECTION_TIMEOUT:
		return SQL_SUCCESS;
	case SQL_ATTR_CURRENT_CATALOG: {
		if (dbc->conn) {
			return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLSetConnectAttr",
			                                   "Connection already established, the database name could not be set.",
			                                   SQLStateType::ST_01S00, dbc->GetDataSourceName());
		}
		SetCurrentCatalog(dbc, reinterpret_cast<CHAR_TYPE *>(value_ptr), string_length);
		return SQL_SUCCESS;
	}
#ifdef SQL_ATTR_DBC_INFO_TOKEN
	case SQL_ATTR_DBC_INFO_TOKEN:
#endif
	case SQL_ATTR_ENLIST_IN_DTC:
	case SQL_ATTR_METADATA_ID:
	case SQL_ATTR_QUIET_MODE:
	case SQL_ATTR_TRACE:
	case SQL_ATTR_TRACEFILE:
	case SQL_ATTR_TRANSLATE_LIB:
	case SQL_ATTR_TRANSLATE_OPTION:
	case SQL_ATTR_TXN_ISOLATION: {
		return SQL_SUCCESS;
	}
	case SQL_ATTR_ACCESS_MODE: {
		// This should never be reached since we handle it at the top level
		// But just in case, return success for Excel compatibility
		return SQL_SUCCESS;
	}
	// Add handling for Excel-specific attributes that might be causing the NO_DATA error
	case 115: // Unknown attribute that Excel is passing
		// For Excel compatibility, accept these attributes silently
		return SQL_SUCCESS;
	default:
		// Log the unknown attribute that's causing the warning
        // logging removed
		
		// For Excel compatibility, return SQL_SUCCESS instead of SQL_SUCCESS_WITH_INFO
		// This prevents the NO_DATA error that Excel interprets as a connection failure
		return SQL_SUCCESS;
	}
}

SQLRETURN SQL_API SQLSetConnectAttr(SQLHDBC connection_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                    SQLINTEGER string_length) {
	return SetConnectAttrInternal<SQLCHAR>(connection_handle, attribute, value_ptr, string_length);
}

SQLRETURN SQL_API SQLSetConnectAttrW(SQLHDBC connection_handle, SQLINTEGER attribute, SQLPOINTER value_ptr,
                                     SQLINTEGER string_length) {
	return SetConnectAttrInternal<SQLWCHAR>(connection_handle, attribute, value_ptr, string_length);
}

template <typename CHAR_TYPE>
static SQLRETURN GetInfoInternal(SQLHDBC connection_handle, SQLUSMALLINT info_type, SQLPOINTER info_value_ptr,
                                 SQLSMALLINT buffer_length, SQLSMALLINT *string_length_ptr) {

	// https://docs.microsoft.com/en-us/sql/odbc/reference/syntax/sqlgetinfo-function?view=sql-server-ver15

	// verify numeric info value type and null value pointer
	if (sparcdb::ApiInfo::IsNumericInfoType(info_type) && info_value_ptr == nullptr) {
		sparcdb::OdbcHandleDbc *dbc = nullptr;
		SQLRETURN ret = ConvertConnection(connection_handle, dbc);
		if (ret != SQL_SUCCESS) {
			return ret;
		}

		return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLGetInfo",
		                                   "Invalid null value pointer for numeric info type.", SQLStateType::ST_HY024,
		                                   dbc->GetDataSourceName());
	}

	// Default strings: YES or NO
	std::string yes_str("Y");
	std::string no_str("N");

	switch (info_type) {
	case SQL_ACCESSIBLE_PROCEDURES: {
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ACCESSIBLE_TABLES: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ACTIVE_ENVIRONMENTS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_AGGREGATE_FUNCTIONS: {
		SQLUINTEGER mask =
		    SQL_AF_ALL | SQL_AF_AVG | SQL_AF_COUNT | SQL_AF_DISTINCT | SQL_AF_MAX | SQL_AF_MIN | SQL_AF_SUM;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ALTER_DOMAIN: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ALTER_TABLE: {
		// options suppoerd by the SparcDB's tables
		SQLUINTEGER mask = SQL_AT_ADD_COLUMN_COLLATION | SQL_AT_ADD_COLUMN_DEFAULT | SQL_AT_ADD_COLUMN_SINGLE |
		                   SQL_AT_ADD_CONSTRAINT | SQL_AT_ADD_TABLE_CONSTRAINT | SQL_AT_DROP_COLUMN_DEFAULT |
		                   SQL_AT_SET_COLUMN_DEFAULT;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ASYNC_DBC_FUNCTIONS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_ASYNC_DBC_NOT_CAPABLE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ASYNC_MODE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_AM_NONE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
#ifdef SQL_ASYNC_NOTIFICATION
	case SQL_ASYNC_NOTIFICATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_ASYNC_NOTIFICATION_NOT_CAPABLE, info_value_ptr,
		                                                string_length_ptr);
		return SQL_SUCCESS;
	}
#endif
	case SQL_BATCH_ROW_COUNT: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_BRC_EXPLICIT, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_BATCH_SUPPORT: {
		SQLUINTEGER mask = SQL_BS_SELECT_EXPLICIT | SQL_BS_ROW_COUNT_EXPLICIT;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_BOOKMARK_PERSISTENCE: {
		// we do not support bookmark, it's is implicit in SparcDB
		/* SQL_BP_CLOSE |
		 * SQL_BP_DELETE |
		 * SQL_BP_DROP |
		 * SQL_BP_OTHER_HSTMT |
		 * SQL_BP_TRANSACTION |
		 * SQL_BP_UPDATE */
		return SQL_SUCCESS;
	}
	case SQL_CATALOG_LOCATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_CL_START, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CATALOG_NAME: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CATALOG_NAME_SEPARATOR: {
		std::string cat_separator(".");
		sparcdb::OdbcUtils::WriteString(cat_separator, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CATALOG_TERM: {
		std::string empty_str("");
		sparcdb::OdbcUtils::WriteString(empty_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CATALOG_USAGE: {
		SQLUINTEGER mask = SQL_CU_DML_STATEMENTS | SQL_CU_TABLE_DEFINITION;
		/* | SQL_CU_PRIVILEGE_DEFINITION |
		 * SQL_CU_INDEX_DEFINITION
		 * SQL_CU_PROCEDURE_INVOCATION |
		 */
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_COLLATION_SEQ: {
		std::string default_collation("UTF-8");
		sparcdb::OdbcUtils::WriteString(default_collation, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_COLUMN_ALIAS: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONCAT_NULL_BEHAVIOR: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_CB_NON_NULL, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	// basically, we used the same conversion rules from MonetBD, it's needed to be tested
	case SQL_CONVERT_TINYINT:
	case SQL_CONVERT_SMALLINT:
	case SQL_CONVERT_INTEGER:
	case SQL_CONVERT_BIGINT: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_BIT | SQL_CVT_CHAR | SQL_CVT_DECIMAL | SQL_CVT_DOUBLE |
		                   SQL_CVT_FLOAT | SQL_CVT_INTEGER | SQL_CVT_LONGVARCHAR | SQL_CVT_NUMERIC | SQL_CVT_REAL |
		                   SQL_CVT_SMALLINT | SQL_CVT_TINYINT | SQL_CVT_VARCHAR;

		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_BINARY:
	case SQL_CONVERT_LONGVARBINARY:
	case SQL_CONVERT_VARBINARY: {
		SQLUINTEGER mask = SQL_CVT_BINARY | SQL_CVT_CHAR | SQL_CVT_LONGVARBINARY | SQL_CVT_LONGVARCHAR |
		                   SQL_CVT_VARBINARY | SQL_CVT_VARCHAR;

		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_BIT: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_BIT | SQL_CVT_CHAR | SQL_CVT_INTEGER | SQL_CVT_LONGVARCHAR |
		                   SQL_CVT_SMALLINT | SQL_CVT_TINYINT | SQL_CVT_VARCHAR;

		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_CHAR:
	case SQL_CONVERT_VARCHAR:
	case SQL_CONVERT_LONGVARCHAR: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_BINARY | SQL_CVT_BIT | SQL_CVT_CHAR | SQL_CVT_DATE |
		                   SQL_CVT_DECIMAL | SQL_CVT_DOUBLE | SQL_CVT_FLOAT | SQL_CVT_INTEGER |
		                   SQL_CVT_INTERVAL_DAY_TIME | SQL_CVT_INTERVAL_YEAR_MONTH | SQL_CVT_LONGVARBINARY |
		                   SQL_CVT_LONGVARCHAR | SQL_CVT_NUMERIC | SQL_CVT_REAL | SQL_CVT_SMALLINT | SQL_CVT_TIME |
		                   SQL_CVT_TIMESTAMP | SQL_CVT_TINYINT | SQL_CVT_VARBINARY | SQL_CVT_VARCHAR;

		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_GUID: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_DATE: {
		SQLUINTEGER mask = SQL_CVT_CHAR | SQL_CVT_DATE | SQL_CVT_LONGVARCHAR | SQL_CVT_TIMESTAMP | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_DECIMAL:
	case SQL_CONVERT_NUMERIC: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_CHAR | SQL_CVT_DECIMAL | SQL_CVT_DOUBLE | SQL_CVT_FLOAT |
		                   SQL_CVT_INTEGER | SQL_CVT_INTERVAL_DAY_TIME | SQL_CVT_LONGVARCHAR | SQL_CVT_NUMERIC |
		                   SQL_CVT_REAL | SQL_CVT_SMALLINT | SQL_CVT_TINYINT | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_DOUBLE:
	case SQL_CONVERT_REAL:
	case SQL_CONVERT_FLOAT: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_CHAR | SQL_CVT_DECIMAL | SQL_CVT_DOUBLE | SQL_CVT_FLOAT |
		                   SQL_CVT_INTEGER | SQL_CVT_LONGVARCHAR | SQL_CVT_NUMERIC | SQL_CVT_REAL | SQL_CVT_SMALLINT |
		                   SQL_CVT_TINYINT | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_INTERVAL_DAY_TIME: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_CHAR | SQL_CVT_INTEGER | SQL_CVT_INTERVAL_DAY_TIME |
		                   SQL_CVT_LONGVARCHAR | SQL_CVT_SMALLINT | SQL_CVT_TIME | SQL_CVT_TINYINT | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_INTERVAL_YEAR_MONTH: {
		SQLUINTEGER mask = SQL_CVT_BIGINT | SQL_CVT_CHAR | SQL_CVT_INTEGER | SQL_CVT_INTERVAL_YEAR_MONTH |
		                   SQL_CVT_LONGVARCHAR | SQL_CVT_SMALLINT | SQL_CVT_TINYINT | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_TIME: {
		SQLUINTEGER mask =
		    SQL_CVT_CHAR | SQL_CVT_INTERVAL_DAY_TIME | SQL_CVT_LONGVARCHAR | SQL_CVT_TIME | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_TIMESTAMP: {
		SQLUINTEGER mask =
		    SQL_CVT_CHAR | SQL_CVT_DATE | SQL_CVT_LONGVARCHAR | SQL_CVT_TIME | SQL_CVT_TIMESTAMP | SQL_CVT_VARCHAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
		// end conversion rules

	case SQL_CONVERT_FUNCTIONS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_FN_CVT_CAST, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CORRELATION_NAME: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_CN_ANY, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CONVERT_WCHAR:
	case SQL_CONVERT_WLONGVARCHAR:
	case SQL_CONVERT_WVARCHAR:
	case SQL_CREATE_ASSERTION:
	case SQL_CREATE_CHARACTER_SET:
	case SQL_CREATE_COLLATION:
	case SQL_CREATE_DOMAIN:
	case SQL_CREATE_TRANSLATION: {
		// "0" means that the statement is not supported.
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CREATE_SCHEMA: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_CS_CREATE_SCHEMA, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CREATE_TABLE: {
		SQLUINTEGER mask = SQL_CT_COLUMN_CONSTRAINT | SQL_CT_COLUMN_DEFAULT | SQL_CT_CONSTRAINT_NAME_DEFINITION |
		                   SQL_CT_CREATE_TABLE | SQL_CT_LOCAL_TEMPORARY | SQL_CT_TABLE_CONSTRAINT |
		                   SQL_CT_COLUMN_COLLATION;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CREATE_VIEW: {
		SQLUINTEGER mask = SQL_CV_CREATE_VIEW | SQL_CV_CHECK_OPTION;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CURSOR_COMMIT_BEHAVIOR: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_CB_PRESERVE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CURSOR_ROLLBACK_BEHAVIOR: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_CB_CLOSE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_CURSOR_SENSITIVITY: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_INSENSITIVE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DATA_SOURCE_NAME: {
		sparcdb::OdbcHandleDbc *dbc = nullptr;
		SQLRETURN ret = ConvertConnection(connection_handle, dbc);
		if (ret != SQL_SUCCESS) {
			return ret;
		}

		sparcdb::OdbcUtils::WriteString(dbc->GetDataSourceName(), reinterpret_cast<CHAR_TYPE *>(info_value_ptr),
		                               buffer_length, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DATA_SOURCE_READ_ONLY: {
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DATABASE_NAME: {
		sparcdb::OdbcHandleDbc *dbc = nullptr;
		SQLRETURN ret = ConvertConnection(connection_handle, dbc);
		if (ret != SQL_SUCCESS) {
			return ret;
		}

		std::string db_name = dbc->GetDatabaseName();
		if (db_name == IN_MEMORY_PATH) {
			db_name = "";
		}
		sparcdb::OdbcUtils::WriteString(db_name, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DATETIME_LITERALS: {
		SQLUINTEGER mask = SQL_DL_SQL92_DATE | SQL_DL_SQL92_TIME | SQL_DL_SQL92_TIMESTAMP | SQL_DL_SQL92_INTERVAL_YEAR |
		                   SQL_DL_SQL92_INTERVAL_MONTH | SQL_DL_SQL92_INTERVAL_DAY | SQL_DL_SQL92_INTERVAL_HOUR |
		                   SQL_DL_SQL92_INTERVAL_MINUTE | SQL_DL_SQL92_INTERVAL_SECOND |
		                   SQL_DL_SQL92_INTERVAL_YEAR_TO_MONTH | SQL_DL_SQL92_INTERVAL_DAY_TO_HOUR |
		                   SQL_DL_SQL92_INTERVAL_DAY_TO_MINUTE | SQL_DL_SQL92_INTERVAL_DAY_TO_SECOND |
		                   SQL_DL_SQL92_INTERVAL_HOUR_TO_MINUTE | SQL_DL_SQL92_INTERVAL_HOUR_TO_SECOND |
		                   SQL_DL_SQL92_INTERVAL_MINUTE_TO_SECOND;

		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DRIVER_NAME:
	case SQL_DBMS_NAME: {
		std::string dbname = "SparcDB";
		sparcdb::OdbcUtils::WriteString(dbname, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
    case SQL_DBMS_VER: {
        // Return a static DBMS version string to avoid executing queries during GetInfo
        // Format: xx.yy.zzzz (per ODBC spec)
        const std::string dbms_ver = "01.00.0000";
        sparcdb::OdbcUtils::WriteString(dbms_ver, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
                                       string_length_ptr);
        return SQL_SUCCESS;
    }
	case SQL_DDL_INDEX: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DEFAULT_TXN_ISOLATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_TXN_SERIALIZABLE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DESCRIBE_PARAMETER: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DM_VER: {
		std::string odbc_major = std::to_string(SQL_SPEC_MAJOR);
		std::string odbc_minor = std::to_string(SQL_SPEC_MINOR);
		// this doesn't seem to be so relevant
		std::string dm_build_version = ".####.####";

		std::string dm_version(odbc_major + "." + odbc_minor + dm_build_version);
		sparcdb::OdbcUtils::WriteString(dm_version, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
#ifdef SQL_DRIVER_AWARE_POOLING_SUPPORTED
	case SQL_DRIVER_AWARE_POOLING_SUPPORTED: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_DRIVER_AWARE_POOLING_NOT_CAPABLE, info_value_ptr,
		                                                string_length_ptr);
		return SQL_SUCCESS;
	}
#endif
		// weird info types ("This information type is implemented by the Driver Manager alone.")
		// case SQL_DRIVER_HDBCSQL_DRIVER_HENV:
		// case SQL_DRIVER_HDESC:
		// case SQL_DRIVER_HSTMT:

	case SQL_DRIVER_ODBC_VER: {
		std::string driver_ver = "03.51";
		sparcdb::OdbcUtils::WriteString(driver_ver, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DRIVER_VER: {
		std::string driver_ver = "03.51.0000";
		sparcdb::OdbcUtils::WriteString(driver_ver, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_ASSERTION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_CHARACTER_SET: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_COLLATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_DOMAIN: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_SCHEMA: {
		SQLUINTEGER mask = SQL_DS_DROP_SCHEMA | SQL_DS_CASCADE | SQL_DS_RESTRICT;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_TABLE: {
		SQLUINTEGER mask = SQL_DT_DROP_TABLE | SQL_DT_CASCADE | SQL_DT_RESTRICT;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_TRANSLATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DROP_VIEW: {
		SQLUINTEGER mask = SQL_DV_DROP_VIEW | SQL_DV_CASCADE | SQL_DV_RESTRICT;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DYNAMIC_CURSOR_ATTRIBUTES1: {
		SQLUINTEGER mask = SQL_CA1_ABSOLUTE | SQL_CA1_NEXT | SQL_CA1_RELATIVE;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DYNAMIC_CURSOR_ATTRIBUTES2: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_EXPRESSIONS_IN_ORDERBY: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_FILE_USAGE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_FILE_NOT_SUPPORTED, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_FORWARD_ONLY_CURSOR_ATTRIBUTES1: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_CA1_NEXT, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_FORWARD_ONLY_CURSOR_ATTRIBUTES2: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_GETDATA_EXTENSIONS: {
		SQLUINTEGER mask = SQL_GD_ANY_COLUMN | SQL_GD_ANY_ORDER | SQL_GD_BOUND | SQL_GD_BLOCK;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_GROUP_BY: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_GB_NO_RELATION, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_IDENTIFIER_CASE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_IC_LOWER, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_IDENTIFIER_QUOTE_CHAR: {
		std::string quote_char("\"");
		sparcdb::OdbcUtils::WriteString(quote_char, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_INDEX_KEYWORDS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_IK_NONE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_INFO_SCHEMA_VIEWS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_INSERT_STATEMENT: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_IS_INSERT_LITERALS, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_INTEGRITY: {
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_KEYSET_CURSOR_ATTRIBUTES1: {
		SQLUINTEGER mask = SQL_CA1_ABSOLUTE | SQL_CA1_NEXT | SQL_CA1_RELATIVE;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_KEYSET_CURSOR_ATTRIBUTES2: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
    case SQL_KEYWORDS: {
        sparcdb::OdbcHandleDbc *dbc = nullptr;
        SQLRETURN ret_dbc = ConvertConnection(connection_handle, dbc);
        if (ret_dbc != SQL_SUCCESS) {
            return ret_dbc;
        }

        if (dbc && dbc->jdbc_bridge && dbc->jdbc_bridge->IsConnected()) {
            const char *reserved = "ADD,ALL,ALTER,AND,ANY,AS,ASC,BETWEEN,BY,CASE,CHECK,CREATE,DATABASE,DEFAULT,DELETE,"
                                   "DESC,DISTINCT,DROP,ELSE,EXISTS,FROM,GROUP,HAVING,IN,INDEX,INSERT,INTO,IS,JOIN,KEY,"
                                   "LEFT,LIKE,NOT,NULL,ON,OR,ORDER,PRIMARY,RIGHT,SELECT,SET,TABLE,THEN,UNION,UNIQUE,"
                                   "UPDATE,VALUES,VIEW,WHEN,WHERE";
            sparcdb::OdbcUtils::WriteString(reserved, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
                                           string_length_ptr);
            return SQL_SUCCESS;
        } else {
            SQLHSTMT hstmt;

            SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, connection_handle, &hstmt);
            if (!SQL_SUCCEEDED(ret)) {
                sparcdb::FreeHandle(SQL_HANDLE_STMT, hstmt);
                return ret;
            }
            ret = SQLExecDirect(
                hstmt, (SQLCHAR *)"SELECT keyword_name FROM sparcdb_keywords() WHERE keyword_category='reserved'", SQL_NTS);
            if (!SQL_SUCCEEDED(ret)) {
                sparcdb::FreeHandle(SQL_HANDLE_STMT, hstmt);
                // Need to handle potential memory leak if keyword is allocated before error
                return ret;
            }

            const size_t keyword_size = 100;
            SQLCHAR *keyword = (SQLCHAR *)malloc(sizeof(SQLCHAR) * keyword_size);
            std::string reserved_keywords;
            while ((ret = SQLFetch(hstmt)) != SQL_NO_DATA) {
                if (!SQL_SUCCEEDED(ret)) {
                    sparcdb::FreeHandle(SQL_HANDLE_STMT, hstmt);
                    free(keyword);
                    return ret;
                }
                ret = SQLGetData(hstmt, 1, SQL_C_CHAR, keyword, keyword_size, nullptr);
                if (!SQL_SUCCEEDED(ret)) {
                    sparcdb::FreeHandle(SQL_HANDLE_STMT, hstmt);
                    free(keyword);
                    return ret;
                }
                reserved_keywords += std::string((char *)keyword) + ",";
            }
            if (!reserved_keywords.empty() && reserved_keywords.back() == ',') {
                // remove last inserted comma
                reserved_keywords.pop_back();
            }
            free(keyword);
            sparcdb::FreeHandle(SQL_HANDLE_STMT, hstmt);

            sparcdb::OdbcUtils::WriteString(reserved_keywords, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
                                           string_length_ptr);
            return SQL_SUCCESS;
        }
    }
	case SQL_LIKE_ESCAPE_CLAUSE: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_MAX_ASYNC_CONCURRENT_STATEMENTS:
	case SQL_MAX_BINARY_LITERAL_LEN:
	case SQL_MAX_CHAR_LITERAL_LEN:
	case SQL_MAX_INDEX_SIZE:
	case SQL_MAX_ROW_SIZE:
	case SQL_MAX_STATEMENT_LEN: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_MAX_CATALOG_NAME_LEN:
	case SQL_MAX_COLUMN_NAME_LEN:
	case SQL_MAX_COLUMNS_IN_GROUP_BY:
	case SQL_MAX_COLUMNS_IN_INDEX:
	case SQL_MAX_COLUMNS_IN_ORDER_BY:
	case SQL_MAX_COLUMNS_IN_SELECT:
	case SQL_MAX_COLUMNS_IN_TABLE:
	case SQL_MAX_CONCURRENT_ACTIVITIES:
	case SQL_MAX_CURSOR_NAME_LEN:
	case SQL_MAX_IDENTIFIER_LEN:
	case SQL_MAX_PROCEDURE_NAME_LEN:
	case SQL_MAX_SCHEMA_NAME_LEN:
	case SQL_MAX_TABLE_NAME_LEN:
	case SQL_MAX_TABLES_IN_SELECT:
	case SQL_MAX_USER_NAME_LEN: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_MAX_DRIVER_CONNECTIONS: {
		// Set in 1, maximum number of active connections
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(1, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_MAX_ROW_SIZE_INCLUDES_LONG: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_MULT_RESULT_SETS: {
		// saying NO beucase of SQLite
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_MULTIPLE_ACTIVE_TXN: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_NEED_LONG_DATA_LEN: {
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_NON_NULLABLE_COLUMNS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_NNC_NON_NULL, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_NULL_COLLATION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_NC_START, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_NUMERIC_FUNCTIONS: {
		SQLUINTEGER mask = SQL_FN_NUM_ABS | SQL_FN_NUM_ACOS | SQL_FN_NUM_ASIN | SQL_FN_NUM_ATAN | SQL_FN_NUM_ATAN2 |
		                   SQL_FN_NUM_CEILING | SQL_FN_NUM_COS | SQL_FN_NUM_COT | SQL_FN_NUM_DEGREES | SQL_FN_NUM_EXP |
		                   SQL_FN_NUM_FLOOR | SQL_FN_NUM_LOG | SQL_FN_NUM_LOG10 | SQL_FN_NUM_MOD | SQL_FN_NUM_PI |
		                   SQL_FN_NUM_POWER | SQL_FN_NUM_RADIANS | SQL_FN_NUM_ROUND | SQL_FN_NUM_SIGN | SQL_FN_NUM_SIN |
		                   SQL_FN_NUM_SQRT | SQL_FN_NUM_TAN;

		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ODBC_INTERFACE_CONFORMANCE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_OIC_CORE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ODBC_API_CONFORMANCE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLSMALLINT>(SQL_OAC_LEVEL1, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	//  This is implemented only in the Driver Manager
	// case SQL_ODBC_VER:
	case SQL_OJ_CAPABILITIES: {
		SQLUINTEGER mask = SQL_OJ_LEFT | SQL_OJ_RIGHT | SQL_OJ_FULL | SQL_OJ_INNER | SQL_OJ_ALL_COMPARISON_OPS;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ORDER_BY_COLUMNS_IN_SELECT: {
		sparcdb::OdbcUtils::WriteString(yes_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_PARAM_ARRAY_ROW_COUNTS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_PARC_BATCH, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_PARAM_ARRAY_SELECTS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_PAS_BATCH, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_POS_OPERATIONS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_PROCEDURE_TERM: {
		sparcdb::OdbcUtils::WriteString("", reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_PROCEDURES: {
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_QUOTED_IDENTIFIER_CASE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_IC_SENSITIVE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_ROW_UPDATES: {
		sparcdb::OdbcUtils::WriteString(no_str, reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SCHEMA_TERM: {
		sparcdb::OdbcUtils::WriteString("schema", reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SCHEMA_USAGE: {
		SQLUINTEGER mask = SQL_SU_DML_STATEMENTS | SQL_SU_TABLE_DEFINITION;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SCROLL_OPTIONS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_SCROLL_OPTIONS, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SEARCH_PATTERN_ESCAPE: {
		sparcdb::OdbcUtils::WriteString("\\", reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SERVER_NAME: {
		sparcdb::OdbcUtils::WriteString("", reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SPECIAL_CHARACTERS: {
		sparcdb::OdbcUtils::WriteString("!%&'()*+,-./;:<=>?@[]^{}|~", reinterpret_cast<CHAR_TYPE *>(info_value_ptr),
		                               buffer_length, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL_CONFORMANCE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_SC_SQL92_ENTRY, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_DATETIME_FUNCTIONS: {
		SQLUINTEGER mask = SQL_SDF_CURRENT_DATE | SQL_SDF_CURRENT_TIME | SQL_SDF_CURRENT_TIMESTAMP;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_FOREIGN_KEY_DELETE_RULE:
	case SQL_SQL92_FOREIGN_KEY_UPDATE_RULE:
	case SQL_SQL92_GRANT: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_NUMERIC_VALUE_FUNCTIONS: {
		SQLUINTEGER mask = SQL_SNVF_BIT_LENGTH | SQL_SNVF_EXTRACT | SQL_SNVF_OCTET_LENGTH | SQL_SNVF_POSITION;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_PREDICATES: {
		SQLUINTEGER mask = SQL_SP_BETWEEN | SQL_SP_COMPARISON | SQL_SP_EXISTS | SQL_SP_IN | SQL_SP_ISNOTNULL |
		                   SQL_SP_ISNULL | SQL_SP_LIKE;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_RELATIONAL_JOIN_OPERATORS: {
		SQLUINTEGER mask = SQL_SRJO_CROSS_JOIN | SQL_SRJO_FULL_OUTER_JOIN | SQL_SRJO_INNER_JOIN |
		                   SQL_SRJO_LEFT_OUTER_JOIN | SQL_SRJO_NATURAL_JOIN | SQL_SRJO_RIGHT_OUTER_JOIN;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_REVOKE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_ROW_VALUE_CONSTRUCTOR: {
		SQLUINTEGER mask = SQL_SRVC_VALUE_EXPRESSION | SQL_SRVC_NULL | SQL_SRVC_DEFAULT | SQL_SRVC_ROW_SUBQUERY;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_STRING_FUNCTIONS: {
		SQLUINTEGER mask = SQL_SSF_CONVERT | SQL_SSF_LOWER | SQL_SSF_UPPER | SQL_SSF_SUBSTRING | SQL_SSF_TRIM_BOTH |
		                   SQL_SSF_TRIM_LEADING | SQL_SSF_TRIM_TRAILING;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SQL92_VALUE_EXPRESSIONS: {
		SQLUINTEGER mask = SQL_SVE_CASE | SQL_SVE_CAST | SQL_SVE_COALESCE | SQL_SVE_NULLIF;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_STANDARD_CLI_CONFORMANCE: {
		// do we comply with SQL_SCC_XOPEN_CLI_VERSION1 | SQL_SCC_ISO92_CLI ??
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_STATIC_CURSOR_ATTRIBUTES1: {
		SQLUINTEGER mask = SQL_CA1_NEXT | SQL_CA1_ABSOLUTE | SQL_CA1_RELATIVE;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_STATIC_CURSOR_ATTRIBUTES2: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_STRING_FUNCTIONS: {
		SQLUINTEGER mask = SQL_FN_STR_ASCII | SQL_FN_STR_BIT_LENGTH | SQL_FN_STR_CONCAT | SQL_FN_STR_LCASE |
		                   SQL_FN_STR_LEFT | SQL_FN_STR_LENGTH | SQL_FN_STR_LOCATE | SQL_FN_STR_LTRIM |
		                   SQL_FN_STR_REPEAT | SQL_FN_STR_REPLACE | SQL_FN_STR_RIGHT | SQL_FN_STR_RTRIM |
		                   SQL_FN_STR_SUBSTRING | SQL_FN_STR_UCASE;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SUBQUERIES: {
		SQLUINTEGER mask =
		    SQL_SQ_CORRELATED_SUBQUERIES | SQL_SQ_COMPARISON | SQL_SQ_EXISTS | SQL_SQ_IN | SQL_SQ_QUANTIFIED;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_SYSTEM_FUNCTIONS: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_TABLE_TERM: {
		sparcdb::OdbcUtils::WriteString("table", reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_TIMEDATE_ADD_INTERVALS:
	case SQL_TIMEDATE_DIFF_INTERVALS: {
		SQLUINTEGER mask = SQL_FN_TSI_FRAC_SECOND | SQL_FN_TSI_SECOND | SQL_FN_TSI_MINUTE | SQL_FN_TSI_HOUR |
		                   SQL_FN_TSI_DAY | SQL_FN_TSI_WEEK | SQL_FN_TSI_MONTH | SQL_FN_TSI_QUARTER | SQL_FN_TSI_YEAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_TIMEDATE_FUNCTIONS: {
		SQLUINTEGER mask = SQL_FN_TD_CURRENT_DATE | SQL_FN_TD_CURRENT_TIME | SQL_FN_TD_CURRENT_TIMESTAMP |
		                   SQL_FN_TD_DAYNAME | SQL_FN_TD_DAYOFMONTH | SQL_FN_TD_DAYOFWEEK | SQL_FN_TD_DAYOFYEAR |
		                   SQL_FN_TD_EXTRACT | SQL_FN_TD_HOUR | SQL_FN_TD_MINUTE | SQL_FN_TD_MONTH |
		                   SQL_FN_TD_MONTHNAME | SQL_FN_TD_NOW | SQL_FN_TD_QUARTER | SQL_FN_TD_SECOND | SQL_FN_TD_WEEK |
		                   SQL_FN_TD_YEAR;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_TXN_CAPABLE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUSMALLINT>(SQL_TC_ALL, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_TXN_ISOLATION_OPTION: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(SQL_TXN_SERIALIZABLE, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_UNION: {
		SQLUINTEGER mask = SQL_U_UNION | SQL_U_UNION_ALL;
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(mask, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_USER_NAME:
	case SQL_XOPEN_CLI_YEAR: {
		sparcdb::OdbcUtils::WriteString("", reinterpret_cast<CHAR_TYPE *>(info_value_ptr), buffer_length,
		                               string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_DTC_TRANSACTION_COST: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	case SQL_RETURN_ESCAPE_CLAUSE: {
		sparcdb::OdbcUtils::StoreWithLength<SQLUINTEGER>(0, info_value_ptr, string_length_ptr);
		return SQL_SUCCESS;
	}
	default:
		sparcdb::OdbcHandleDbc *dbc = nullptr;
		SQLRETURN ret = ConvertConnection(connection_handle, dbc);
		if (ret != SQL_SUCCESS) {
			return ret;
		}

		// return SQL_SUCCESS, but with a record message
		std::string msg = "Unrecognized attribute: " + std::to_string(info_type);
		return sparcdb::SetDiagnosticRecord(dbc, SQL_SUCCESS, "SQLGetInfo", msg, SQLStateType::ST_HY092,
		                                   dbc->GetDataSourceName());
	}
} // end SQLGetInfo

SQLRETURN SQL_API SQLGetInfo(SQLHDBC connection_handle, SQLUSMALLINT info_type, SQLPOINTER info_value_ptr,
                             SQLSMALLINT buffer_length, SQLSMALLINT *string_length_ptr) {
	return GetInfoInternal<SQLCHAR>(connection_handle, info_type, info_value_ptr, buffer_length, string_length_ptr);
}

SQLRETURN SQL_API SQLGetInfoW(SQLHDBC connection_handle, SQLUSMALLINT info_type, SQLPOINTER info_value_ptr,
                              SQLSMALLINT buffer_length, SQLSMALLINT *string_length_ptr) {
	return GetInfoInternal<SQLWCHAR>(connection_handle, info_type, info_value_ptr, buffer_length, string_length_ptr);
}

/**
 * @brief Requests a commit or rollback operation for all active operations on all statements associated with a
 * connection. https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlendtran-function?view=sql-server-ver15
 * @param handle_type Can either be SQL_HANDLE_ENV or SQL_HANDLE_DBC
 * @param handle The input handle
 * @param completion_type Can either be SQL_COMMIT or SQL_ROLLBACK
 *
 * For more about committing and rolling back transactions, see:
 * https://learn.microsoft.com/en-us/sql/odbc/reference/develop-app/committing-and-rolling-back-transactions?view=sql-server-ver15
 *
 * @return
 */
SQLRETURN SQL_API SQLEndTran(SQLSMALLINT handle_type, SQLHANDLE handle, SQLSMALLINT completion_type) {
	if (handle_type != SQL_HANDLE_DBC) { // theoretically this can also be done on env but no no no
		return sparcdb::SetDiagnosticRecord(static_cast<sparcdb::OdbcHandle *>(handle), SQL_ERROR, "SQLEndTran",
		                                   "Invalid handle type, must be SQL_HANDLE_DBC.", SQLStateType::ST_HY092, "");
	}

	sparcdb::OdbcHandleDbc *dbc = nullptr;
	SQLRETURN ret = ConvertConnection(handle, dbc);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	switch (completion_type) {
	case SQL_COMMIT:
		// it needs to materialize the result set because ODBC can still fetch after a commit
		if (dbc->MaterializeResult() != SQL_SUCCESS) {
			// for some reason we couldn't materialize the result set
			return SQL_ERROR; // TODO add a proper error message
		}
		if (dbc->conn->IsAutoCommit()) {
			return SQL_SUCCESS;
		}
		dbc->conn->Commit();
		return SQL_SUCCESS;
	case SQL_ROLLBACK:
		try {
			dbc->conn->Rollback();
			return SQL_SUCCESS;
		} catch (std::exception &ex) {
			sparcdb::ErrorData parsed_error(ex);
			return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLEndTran", parsed_error.RawMessage(),
			                                   SQLStateType::ST_HY115, dbc->GetDataSourceName());
		}
	default:
		return sparcdb::SetDiagnosticRecord(dbc, SQL_ERROR, "SQLEndTran", "Invalid completion type.",
		                                   SQLStateType::ST_HY012, dbc->GetDataSourceName());
	}
}
