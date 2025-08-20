#include "handle_functions.hpp"
#include "odbc_fetch.hpp"
#include "odbc_utils.hpp"
#include "parameter_descriptor.hpp"
#include <fstream>
#include "sparcdb.hpp"
#include "sparcdb/common/virtual_file_system.hpp"

SQLRETURN sparcdb::SetDiagnosticRecord(OdbcHandle *handle, const SQLRETURN &ret, const std::string &component,
                                      const std::string &msg, const SQLStateType &sqlstate_type,
                                      const std::string &server_name) {
	DiagRecord diag_rec(msg, sqlstate_type, server_name);

	handle->odbc_diagnostic->FormatDiagnosticMessage(diag_rec, server_name, component);
	handle->odbc_diagnostic->AddDiagRecord(diag_rec);
	return ret;
}

SQLRETURN sparcdb::ConvertHandle(SQLHANDLE &handle, OdbcHandle *&hdl) {
	if (!handle) {
		return SQL_INVALID_HANDLE;
	}

	hdl = static_cast<OdbcHandle *>(handle);
	if (!hdl->odbc_diagnostic) {
		return SQL_INVALID_HANDLE;
	}

	return SQL_SUCCESS;
}

SQLRETURN sparcdb::ConvertEnvironment(SQLHANDLE &environment_handle, OdbcHandleEnv *&env) {
	if (!environment_handle) {
		return SQL_INVALID_HANDLE;
	}
	env = static_cast<OdbcHandleEnv *>(environment_handle);
	if (env->type != OdbcHandleType::ENV) {
		return SQL_INVALID_HANDLE;
	}
	
	// Debug: Check environment status
    // logging removed
	
    // In JDBC-only mode, env->db may be null. Do not fail here.

	return SQL_SUCCESS;
}

SQLRETURN sparcdb::ConvertConnection(SQLHANDLE &connection_handle, OdbcHandleDbc *&dbc) {
	if (!connection_handle) {
		return SQL_INVALID_HANDLE;
	}
	dbc = static_cast<OdbcHandleDbc *>(connection_handle);
	if (dbc->type != OdbcHandleType::DBC) {
		return SQL_INVALID_HANDLE;
	}
	
	// Debug: Check connection status when connection handle is validated
    // logging removed
	
    // In JDBC-only mode, we may not have a SparcDB connection. Do not create fallback here.

	// ODBC requires to clean up the diagnostic for every ODBC function call
	dbc->odbc_diagnostic->Clean();

	return SQL_SUCCESS;
}

SQLRETURN sparcdb::ConvertHSTMT(SQLHANDLE &statement_handle, OdbcHandleStmt *&hstmt) {
	if (!statement_handle) {
		return SQL_INVALID_HANDLE;
	}
	hstmt = static_cast<OdbcHandleStmt *>(statement_handle);
	if (hstmt->type != OdbcHandleType::STMT) {
		return SQL_INVALID_HANDLE;
	}
	
	// Debug: Check connection status when statement is actually used
    // logging removed
	
    if (!hstmt->dbc || !hstmt->dbc->conn) {
        // In JDBC-only mode, allow statements without SparcDB connection as long as JDBC is connected
        if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->IsConnected()) {
            // Clean diagnostics and continue
            hstmt->odbc_diagnostic->Clean();
            return SQL_SUCCESS;
        }
        // logging removed
        return SetDiagnosticRecord(hstmt, SQL_ERROR, "dbc", "No database connection found", SQLStateType::ST_08003, "");
    }

	// ODBC requires to clean up the diagnostic for every ODBC function call
	hstmt->odbc_diagnostic->Clean();

	return SQL_SUCCESS;
}

SQLRETURN sparcdb::ConvertHSTMTPrepared(SQLHANDLE &statement_handle, OdbcHandleStmt *&hstmt) {
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}
    // When using the JDBC bridge path, we may not have a SparcDB prepared statement
    // Allow execution to proceed in that case
    if (!hstmt->stmt) {
        if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->IsConnected()) {
            return SQL_SUCCESS;
        }
        return SetDiagnosticRecord(hstmt, SQL_ERROR, "stmt", "No statement found", SQLStateType::ST_HY000, "");
    }
	if (hstmt->stmt->HasError()) {
		return SetDiagnosticRecord(hstmt, SQL_ERROR, "stmt", hstmt->stmt->GetError(), SQLStateType::ST_HY000,
		                           hstmt->dbc->GetDataSourceName());
	}
	return SQL_SUCCESS;
}

SQLRETURN sparcdb::ConvertHSTMTResult(SQLHANDLE &statement_handle, OdbcHandleStmt *&hstmt) {
	SQLRETURN ret = ConvertHSTMT(statement_handle, hstmt);
	if (ret != SQL_SUCCESS) {
		return ret;
	}
    // When using the JDBC bridge path, the SparcDB result set may be empty
    if (!hstmt->res) {
        if (hstmt->dbc && hstmt->dbc->jdbc_bridge && hstmt->dbc->jdbc_bridge->HasResults()) {
            return SQL_SUCCESS;
        }
        return SetDiagnosticRecord(hstmt, SQL_ERROR, "stmt", "No result set found", SQLStateType::ST_HY000,
                                   hstmt->dbc->GetDataSourceName());
    }
	if (hstmt->res->HasError()) {
		return SetDiagnosticRecord(hstmt, SQL_ERROR, "stmt", hstmt->stmt->GetError(), SQLStateType::ST_HY000,
		                           hstmt->dbc->GetDataSourceName());
	}
	return SQL_SUCCESS;
}

SQLRETURN sparcdb::ConvertDescriptor(SQLHANDLE &descriptor_handle, sparcdb::OdbcHandleDesc *&desc) {
	if (!descriptor_handle) {
		return SQL_INVALID_HANDLE;
	}

	desc = static_cast<OdbcHandleDesc *>(descriptor_handle);
	if (desc->type != OdbcHandleType::DESC) {
		return SQL_INVALID_HANDLE;
	}
	return SQL_SUCCESS;
}
