#include "sparcdb_odbc.hpp"
#include "statement_functions.hpp"
#include "handle_functions.hpp"
#include "api_info.hpp"
#include "parameter_descriptor.hpp"
#include "widechar.hpp"
#include "jdbc_statement.hpp"
#include <fstream>

#include "sparcdb/main/prepared_statement_data.hpp"

using sparcdb::hugeint_t;
using sparcdb::idx_t;
using sparcdb::Load;
using sparcdb::LogicalType;
using sparcdb::Value;

/**
 * @brief Binds a buffer to a parameter marker.  See the ODBC documentation for more details, as the arguments are very
 * complex. https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlbindparameter-function?view=sql-server-ver16
 * @param statement_handle
 * @param parameter_number Parameter number, starting at 1 and increasing for each parameter in the statement.
 * @param input_output_type Input/output type of the bound parameter.
 * @param value_type C data type of the parameter.
 * @param parameter_type SQL data type of the parameter.
 * @param column_size The size of the column or expression in characters.
 * @param decimal_digits The decimal digits of the column or expression.
 * @param parameter_value_ptr A pointer to a buffer for the parameter value.
 * @param buffer_length The length of the parameter value buffer in bytes.
 * @param str_len_or_ind_ptr A pointer to a buffer for the parameter length or indicator value.
 * @return SQL return code
 */
SQLRETURN SQL_API SQLBindParameter(SQLHSTMT statement_handle, SQLUSMALLINT parameter_number,
                                   SQLSMALLINT input_output_type, SQLSMALLINT value_type, SQLSMALLINT parameter_type,
                                   SQLULEN column_size, SQLSMALLINT decimal_digits, SQLPOINTER parameter_value_ptr,
                                   SQLLEN buffer_length, SQLLEN *str_len_or_ind_ptr) {
	return sparcdb::BindParameterStmt(statement_handle, parameter_number, input_output_type, value_type, parameter_type,
	                                 column_size, decimal_digits, parameter_value_ptr, buffer_length,
	                                 str_len_or_ind_ptr);
}

/**
 * @brief
 * Executes a prepared statement.
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlexecute-function?view=sql-server-ver16
 * @param statement_handle The statement handle
 */
SQLRETURN SQL_API SQLExecute(SQLHSTMT statement_handle) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
        std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
        if (err.is_open()) {
            err << "SQLExecute: ConvertHSTMT failed with ret=" << ret << std::endl;
        }
		return ret;
	}

	// JDBC path: execute previously prepared SQL text via JDBC
	if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->IsConnected()) {
        // Log and accept both prepared and direct execution flows
        if (hstmt->jdbc_sql_prepared.empty()) {
            // logging removed
            // If there's already a JDBC result open, treat as success; otherwise error
            if (hstmt->dbc->jdbc_bridge->HasResults()) {
                return SQL_SUCCESS;
            }
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "SQLExecute: no prepared SQL while JDBC active" << std::endl;
            }
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLExecute", "No SQL prepared for JDBC execution",
                                               sparcdb::SQLStateType::ST_HY000, hstmt->dbc->GetDataSourceName());
        }
        com::datasparc::JDBCStatement jdbc_stmt(hstmt->dbc->jdbc_bridge.get());
        SQLRETURN erc = jdbc_stmt.ExecuteDirect(statement_handle, hstmt->jdbc_sql_prepared);
        // Clear after execution
        hstmt->jdbc_sql_prepared.clear();
        if (!SQL_SUCCEEDED(erc)) {
            std::ofstream err("C:\\temp\\datasparc_error.log", std::ios::app);
            if (err.is_open()) {
                err << "SQLExecute(JDBC) failed. SQL=[" << hstmt->jdbc_sql_prepared << "]"
                    << "; last_error=" << hstmt->dbc->jdbc_bridge->LastError() << std::endl;
            }
        }
        return erc;
	}

	return sparcdb::BatchExecuteStmt(hstmt);
}

/**
 * @brief
 * Returns the number of columns in the result set.
 * @param statement_handle The statement handle
 * @param column_count_ptr The number of columns in the result set, gets set by the function
 */
SQLRETURN SQL_API SQLNumResultCols(SQLHSTMT statement_handle, SQLSMALLINT *column_count_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	if (!column_count_ptr) {
		return SQL_ERROR;
	}
    // Support JDBC path where SparcDB prepared statement may not exist
    if (!hstmt->stmt && hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->IsConnected()) {
        *column_count_ptr = (SQLSMALLINT)hstmt->dbc->jdbc_bridge->GetColumnCount();
        return SQL_SUCCESS;
    }
    *column_count_ptr = (SQLSMALLINT)hstmt->stmt->ColumnCount();

	if (hstmt->stmt->data->statement_type != sparcdb::StatementType::SELECT_STATEMENT) {
		*column_count_ptr = 0;
	}
	return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLNumParams(SQLHSTMT statement_handle, SQLSMALLINT *parameter_count_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	if (!parameter_count_ptr) {
		return SQL_ERROR;
	}
	*parameter_count_ptr = (SQLSMALLINT)hstmt->stmt->named_param_map.size();
	return SQL_SUCCESS;
}

/**
 * @brief Binds a buffer to a column in the result set.
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlbindcol-function?view=sql-server-ver16#row-wise-binding
 * @param statement_handle
 * @param column_number
 * @param target_type The C data type of the application data buffer (SQL_C_CHAR, SQL_C_LONG, etc.) (see Data Types
 * https://learn.microsoft.com/en-us/sql/odbc/reference/appendixes/c-data-types?view=sql-server-ver16)
 * @param target_value_ptr A pointer to the data buffer to bind the column to, that is filled with the data from the
 * column when SQLFetch or SQLFetchScroll is called. The data type of the buffer must be the same as the data type of
 * the column
 * @param buffer_length Length of the buffer in bytes
 * @param str_len_or_ind_ptr A pointer to the length/indicator buffer to bind to the column.  Can be filled with the
 * length of the data in the column, or potentially other values depending on which function is called.
 * @return SQL return code
 */
SQLRETURN SQL_API SQLBindCol(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLSMALLINT target_type,
                             SQLPOINTER target_value_ptr, SQLLEN buffer_length, SQLLEN *str_len_or_ind_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	D_ASSERT(column_number > 0);

	if (column_number > hstmt->bound_cols.size()) {
		hstmt->bound_cols.resize(column_number);
	}

	size_t col_nr_internal = column_number - 1;

	hstmt->bound_cols[col_nr_internal].type = target_type;
	hstmt->bound_cols[col_nr_internal].ptr = target_value_ptr;
	hstmt->bound_cols[col_nr_internal].len = buffer_length;
	hstmt->bound_cols[col_nr_internal].strlen_or_ind = str_len_or_ind_ptr;

	return SQL_SUCCESS;
}

// https://docs.microsoft.com/en-us/sql/odbc/reference/syntax/sqldescribeparam-function
SQLRETURN SQL_API SQLDescribeParam(SQLHSTMT statement_handle, SQLUSMALLINT parameter_number, SQLSMALLINT *data_type_ptr,
                                   SQLULEN *parameter_size_ptr, SQLSMALLINT *decimal_digits_ptr,
                                   SQLSMALLINT *nullable_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	if (parameter_number <= 0 || parameter_number > hstmt->stmt->named_param_map.size()) {
		return SQL_ERROR;
	}
	// TODO make global maps with type mappings for sparcdb <> odbc
	auto odbc_type = SQL_UNKNOWN_TYPE;
	auto odbc_size = 0;
	auto identifier = std::to_string(parameter_number);
	auto param_type_id = hstmt->stmt->data->GetType(identifier).id();
	switch (param_type_id) {
	case sparcdb::LogicalTypeId::VARCHAR:
		odbc_type = SQL_VARCHAR;
		odbc_size = SQL_NO_TOTAL;
		break;
	case sparcdb::LogicalTypeId::FLOAT:
		odbc_type = SQL_FLOAT;
		odbc_size = sizeof(float);
		break;
	case sparcdb::LogicalTypeId::DOUBLE:
		odbc_type = SQL_DOUBLE;
		odbc_size = sizeof(double);
		break;
	case sparcdb::LogicalTypeId::SMALLINT:
		odbc_type = SQL_SMALLINT;
		odbc_size = sizeof(int16_t);
		break;
	case sparcdb::LogicalTypeId::INTEGER:
		odbc_type = SQL_INTEGER;
		odbc_size = sizeof(int32_t);
		break;
	default:
		// TODO probably more types should be supported here ay
		return SQL_ERROR;
	}
	if (data_type_ptr) {
		*data_type_ptr = odbc_type;
	}
	if (parameter_size_ptr) {
		*parameter_size_ptr = odbc_size;
	}
	// TODO decimal_digits_ptr
	if (nullable_ptr) {
		*nullable_ptr = SQL_NULLABLE_UNKNOWN;
	}
	return SQL_SUCCESS;
}

static SQLRETURN DescribeColInternal(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLCHAR *column_name,
                                     SQLSMALLINT buffer_length, SQLSMALLINT *name_length_ptr,
                                     SQLSMALLINT *data_type_ptr, SQLULEN *column_size_ptr,
                                     SQLSMALLINT *decimal_digits_ptr, SQLSMALLINT *nullable_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

    // JDBC path: describe using JDBC ResultSetMetaData
    if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->HasResults()) {
        auto *jdbc = hstmt->dbc->jdbc_bridge.get();
        int col_count = jdbc->GetColumnCount();
        if (column_number < 1 || (col_count > 0 && column_number > (SQLUSMALLINT)col_count)) {
            return sparcdb::SetDiagnosticRecord(hstmt, SQL_ERROR, "SQLDescribeCol", "Invalid descriptor index",
                                               sparcdb::SQLStateType::ST_07009, hstmt->dbc->GetDataSourceName());
        }
        if (column_name) {
            std::string name = jdbc->GetColumnName((int)column_number);
            sparcdb::OdbcUtils::WriteString(name, column_name, buffer_length, name_length_ptr);
        }
        if (data_type_ptr) {
            int jdbc_type = jdbc->GetColumnType((int)column_number);
            SQLSMALLINT odbc_type;
            switch (jdbc_type) {
                case 4: odbc_type = SQL_INTEGER; break;
                case 12: odbc_type = SQL_VARCHAR; break;
                case 1: odbc_type = SQL_CHAR; break;
                case 8: odbc_type = SQL_DOUBLE; break;
                case 6: odbc_type = SQL_FLOAT; break;
                case 5: odbc_type = SQL_SMALLINT; break;
                case -5: odbc_type = SQL_BIGINT; break;
                case 3: odbc_type = SQL_DECIMAL; break;
                case 2: odbc_type = SQL_NUMERIC; break;
                case 91: odbc_type = SQL_TYPE_DATE; break;
                case 92: odbc_type = SQL_TYPE_TIME; break;
                case 93: odbc_type = SQL_TYPE_TIMESTAMP; break;
                case -1: odbc_type = SQL_LONGVARCHAR; break;
                case 16: odbc_type = SQL_BIT; break;
                default: odbc_type = SQL_VARCHAR; break;
            }
            *data_type_ptr = odbc_type;
        }
        if (column_size_ptr) {
            *column_size_ptr = 0;
        }
        if (decimal_digits_ptr) {
            *decimal_digits_ptr = 0;
        }
        if (nullable_ptr) {
            *nullable_ptr = SQL_NULLABLE_UNKNOWN;
        }
        return SQL_SUCCESS;
    }

	if (column_number > hstmt->stmt->ColumnCount()) {
		return SQL_ERROR;
	}

	sparcdb::idx_t col_idx = column_number - 1;

	sparcdb::OdbcUtils::WriteString(hstmt->stmt->GetNames()[col_idx], column_name, buffer_length, name_length_ptr);

	LogicalType col_type = hstmt->stmt->GetTypes()[col_idx];

	if (data_type_ptr) {
		*data_type_ptr = sparcdb::ApiInfo::FindRelatedSQLType(col_type.id());
	}
	if (column_size_ptr) {
		*column_size_ptr = sparcdb::ApiInfo::GetColumnSize(hstmt->stmt->GetTypes()[col_idx]);
	}
	if (decimal_digits_ptr) {
		*decimal_digits_ptr = 0;
		if (col_type.id() == sparcdb::LogicalTypeId::DECIMAL) {
			*decimal_digits_ptr = sparcdb::DecimalType::GetScale(col_type);
		}
	}
	if (nullable_ptr) {
		*nullable_ptr = SQL_NULLABLE_UNKNOWN;
	}
	return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLDescribeCol(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLCHAR *column_name,
                                 SQLSMALLINT buffer_length, SQLSMALLINT *name_length_ptr, SQLSMALLINT *data_type_ptr,
                                 SQLULEN *column_size_ptr, SQLSMALLINT *decimal_digits_ptr, SQLSMALLINT *nullable_ptr) {
	return DescribeColInternal(statement_handle, column_number, column_name, buffer_length, name_length_ptr,
	                           data_type_ptr, column_size_ptr, decimal_digits_ptr, nullable_ptr);
}

SQLRETURN SQL_API SQLDescribeColW(SQLHSTMT statement_handle, SQLUSMALLINT column_number, SQLWCHAR *column_name,
                                  SQLSMALLINT buffer_length, SQLSMALLINT *name_length_ptr, SQLSMALLINT *data_type_ptr,
                                  SQLULEN *column_size_ptr, SQLSMALLINT *decimal_digits_ptr,
                                  SQLSMALLINT *nullable_ptr) {
	auto column_name_vec = sparcdb::widechar::utf8_alloc_out_vec(buffer_length);
	auto ret = DescribeColInternal(statement_handle, column_number, column_name_vec.data(),
	                               static_cast<SQLSMALLINT>(column_name_vec.size()), name_length_ptr, data_type_ptr,
	                               column_size_ptr, decimal_digits_ptr, nullable_ptr);
	sparcdb::widechar::utf16_write_str(ret, column_name_vec, column_name, buffer_length, name_length_ptr);
	return ret;
}

/**
 * @brief Used together with SQLPutData and SQLGetData to support binding to a column or parameter data.
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlparamdata-function?view=sql-server-ver15
 * @param statement_handle
 * @param value_ptr_ptr Pointer to a buffer in which to return the address of the bound data buffer.
 * @return
 */
SQLRETURN SQL_API SQLParamData(SQLHSTMT statement_handle, SQLPOINTER *value_ptr_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	ret = hstmt->param_desc->GetNextParam(value_ptr_ptr);
	if (ret != SQL_NO_DATA) {
		return ret;
	}
	// should try to get value from bound columns
	return SQL_SUCCESS;
}

/**
 * @brief Allows the application to set data for a parameter or column at execution time.
 * https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlputdata-function?view=sql-server-ver15
 * @param statement_handle
 * @param data_ptr Pointer to a buffer containing the data to be sent to the data source.  Must be in the C data type
 * specified in SQLBindParameter or SQLBindCol.
 * @param str_len_or_ind_ptr Length of data_ptr.
 * @return
 */
SQLRETURN SQL_API SQLPutData(SQLHSTMT statement_handle, SQLPOINTER data_ptr, SQLLEN str_len_or_ind_ptr) {
	sparcdb::OdbcHandleStmt *hstmt = nullptr;
	SQLRETURN ret = ConvertHSTMTPrepared(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}

	ret = hstmt->param_desc->PutData(data_ptr, str_len_or_ind_ptr);
	if (ret == SQL_SUCCESS) {
		return ret;
	}

	// should try to put value into bound columns
	return SQL_SUCCESS;
}
