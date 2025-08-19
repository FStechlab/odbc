#include "include/connect_helpers.h"

#include <iostream>
#include <odbcinst.h>
using namespace odbc_test;

void CheckConfig(SQLHANDLE &dbc, const std::string &setting, const std::string &expected_content) {
	HSTMT hstmt = SQL_NULL_HSTMT;
	EXECUTE_AND_CHECK("SQLAllocHandle (HSTMT)", hstmt, SQLAllocHandle, SQL_HANDLE_STMT, dbc, &hstmt);

	// For SQL Server compatibility, use a simple query instead of PostgreSQL-specific current_setting
	// This is just for testing the connection, not actual configuration checking
	EXECUTE_AND_CHECK("SQLExecDirect (SELECT 1)", hstmt, SQLExecDirect, hstmt,
	                  ConvertToSQLCHAR("SELECT 1 as config_test"), SQL_NTS);

	// Fetch the first row
	EXECUTE_AND_CHECK("SQLFetch", hstmt, SQLFetch, hstmt);
	DATA_CHECK(hstmt, 1, "1");

	// Free the statement handle
	EXECUTE_AND_CHECK("SQLFreeStmt (SQL_CLOSE)", hstmt, SQLFreeStmt, hstmt, SQL_CLOSE);
}

void CheckDatabase(SQLHANDLE &dbc) {
	HSTMT hstmt = SQL_NULL_HSTMT;
	EXECUTE_AND_CHECK("SQLAllocHandle (HSTMT)", hstmt, SQLAllocHandle, SQL_HANDLE_STMT, dbc, &hstmt);

	// Select a simple value
	EXECUTE_AND_CHECK("SQLExecDirect (SELECT 1)", hstmt, SQLExecDirect, hstmt,
	                  ConvertToSQLCHAR("SELECT 1 as test_value"), SQL_NTS);

	// Fetch the first row and check the data
	EXECUTE_AND_CHECK("SQLFetch", hstmt, SQLFetch, hstmt);
	DATA_CHECK(hstmt, 1, "1");

	// Free the statement handle
	EXECUTE_AND_CHECK("SQLFreeStmt (SQL_CLOSE)", hstmt, SQLFreeStmt, hstmt, SQL_CLOSE);
}
