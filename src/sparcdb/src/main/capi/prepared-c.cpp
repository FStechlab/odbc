#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/main/query_result.hpp"
#include "sparcdb/main/prepared_statement_data.hpp"
#include "sparcdb/common/types/decimal.hpp"
#include "sparcdb/common/uhugeint.hpp"
#include "sparcdb/common/optional_ptr.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"

using sparcdb::case_insensitive_map_t;
using sparcdb::Connection;
using sparcdb::date_t;
using sparcdb::dtime_t;
using sparcdb::ErrorData;
using sparcdb::ExtractStatementsWrapper;
using sparcdb::hugeint_t;
using sparcdb::LogicalType;
using sparcdb::MaterializedQueryResult;
using sparcdb::optional_ptr;
using sparcdb::PreparedStatementWrapper;
using sparcdb::QueryResultType;
using sparcdb::StringUtil;
using sparcdb::timestamp_t;
using sparcdb::uhugeint_t;
using sparcdb::Value;

idx_t sparcdb_extract_statements(sparcdb_connection connection, const char *query,
                                sparcdb_extracted_statements *out_extracted_statements) {
	if (!connection || !query || !out_extracted_statements) {
		return 0;
	}
	auto wrapper = new ExtractStatementsWrapper();
	Connection *conn = reinterpret_cast<Connection *>(connection);
	try {
		wrapper->statements = conn->ExtractStatements(query);
	} catch (const std::exception &ex) {
		ErrorData error(ex);
		wrapper->error = error.Message();
	}

	*out_extracted_statements = (sparcdb_extracted_statements)wrapper;
	return wrapper->statements.size();
}

sparcdb_state sparcdb_prepare_extracted_statement(sparcdb_connection connection,
                                                sparcdb_extracted_statements extracted_statements, idx_t index,
                                                sparcdb_prepared_statement *out_prepared_statement) {
	Connection *conn = reinterpret_cast<Connection *>(connection);
	auto source_wrapper = (ExtractStatementsWrapper *)extracted_statements;

	if (!connection || !out_prepared_statement || index >= source_wrapper->statements.size()) {
		return SparcDBError;
	}
	auto wrapper = new PreparedStatementWrapper();
	wrapper->statement = conn->Prepare(std::move(source_wrapper->statements[index]));

	*out_prepared_statement = (sparcdb_prepared_statement)wrapper;
	return wrapper->statement->HasError() ? SparcDBError : SparcDBSuccess;
}

const char *sparcdb_extract_statements_error(sparcdb_extracted_statements extracted_statements) {
	auto wrapper = (ExtractStatementsWrapper *)extracted_statements;
	if (!wrapper || wrapper->error.empty()) {
		return nullptr;
	}
	return wrapper->error.c_str();
}

sparcdb_state sparcdb_prepare(sparcdb_connection connection, const char *query,
                            sparcdb_prepared_statement *out_prepared_statement) {
	if (!connection || !query || !out_prepared_statement) {
		return SparcDBError;
	}
	auto wrapper = new PreparedStatementWrapper();
	Connection *conn = reinterpret_cast<Connection *>(connection);
	wrapper->statement = conn->Prepare(query);
	*out_prepared_statement = reinterpret_cast<sparcdb_prepared_statement>(wrapper);
	return !wrapper->statement->HasError() ? SparcDBSuccess : SparcDBError;
}

const char *sparcdb_prepare_error(sparcdb_prepared_statement prepared_statement) {
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || !wrapper->statement->HasError()) {
		return nullptr;
	}
	return wrapper->statement->error.Message().c_str();
}

idx_t sparcdb_nparams(sparcdb_prepared_statement prepared_statement) {
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return 0;
	}
	return wrapper->statement->named_param_map.size();
}

static sparcdb::string sparcdb_parameter_name_internal(sparcdb_prepared_statement prepared_statement, idx_t index) {
	auto wrapper = (PreparedStatementWrapper *)prepared_statement;
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return sparcdb::string();
	}
	if (index > wrapper->statement->named_param_map.size()) {
		return sparcdb::string();
	}
	for (auto &item : wrapper->statement->named_param_map) {
		auto &identifier = item.first;
		auto &param_idx = item.second;
		if (param_idx == index) {
			// Found the matching parameter
			return identifier;
		}
	}
	// No parameter was found with this index
	return sparcdb::string();
}

const char *sparcdb_parameter_name(sparcdb_prepared_statement prepared_statement, idx_t index) {
	auto identifier = sparcdb_parameter_name_internal(prepared_statement, index);
	if (identifier == sparcdb::string()) {
		return NULL;
	}
	return strdup(identifier.c_str());
}

sparcdb_type sparcdb_param_type(sparcdb_prepared_statement prepared_statement, idx_t param_idx) {
	auto logical_type = sparcdb_param_logical_type(prepared_statement, param_idx);
	if (!logical_type) {
		return SPARCDB_TYPE_INVALID;
	}

	auto type = sparcdb_get_type_id(logical_type);

	sparcdb_destroy_logical_type(&logical_type);

	return type;
}

sparcdb_logical_type sparcdb_param_logical_type(sparcdb_prepared_statement prepared_statement, idx_t param_idx) {
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return nullptr;
	}

	auto identifier = sparcdb_parameter_name_internal(prepared_statement, param_idx);
	if (identifier == sparcdb::string()) {
		return nullptr;
	}

	LogicalType param_type;

	if (wrapper->statement->data->TryGetType(identifier, param_type)) {
		return reinterpret_cast<sparcdb_logical_type>(new LogicalType(param_type));
	}
	// The value_map is gone after executing the prepared statement
	// See if this is the case and we still have a value registered for it
	auto it = wrapper->values.find(identifier);
	if (it != wrapper->values.end()) {
		return reinterpret_cast<sparcdb_logical_type>(new LogicalType(it->second.return_type));
	}
	return nullptr;
}

sparcdb_state sparcdb_clear_bindings(sparcdb_prepared_statement prepared_statement) {
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return SparcDBError;
	}
	wrapper->values.clear();
	return SparcDBSuccess;
}

sparcdb_state sparcdb_bind_value(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_value val) {
	auto value = reinterpret_cast<Value *>(val);
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return SparcDBError;
	}
	if (param_idx <= 0 || param_idx > wrapper->statement->named_param_map.size()) {
		wrapper->statement->error =
		    sparcdb::InvalidInputException("Can not bind to parameter number %d, statement only has %d parameter(s)",
		                                  param_idx, wrapper->statement->named_param_map.size());
		return SparcDBError;
	}
	auto identifier = sparcdb_parameter_name_internal(prepared_statement, param_idx);
	wrapper->values[identifier] = sparcdb::BoundParameterData(*value);
	return SparcDBSuccess;
}

sparcdb_state sparcdb_bind_parameter_index(sparcdb_prepared_statement prepared_statement, idx_t *param_idx_out,
                                         const char *name_p) {
	auto wrapper = (PreparedStatementWrapper *)prepared_statement;
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return SparcDBError;
	}
	if (!name_p || !param_idx_out) {
		return SparcDBError;
	}
	auto name = std::string(name_p);
	for (auto &pair : wrapper->statement->named_param_map) {
		if (sparcdb::StringUtil::CIEquals(pair.first, name)) {
			*param_idx_out = pair.second;
			return SparcDBSuccess;
		}
	}
	return SparcDBError;
}

sparcdb_state sparcdb_bind_boolean(sparcdb_prepared_statement prepared_statement, idx_t param_idx, bool val) {
	auto value = Value::BOOLEAN(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_int8(sparcdb_prepared_statement prepared_statement, idx_t param_idx, int8_t val) {
	auto value = Value::TINYINT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_int16(sparcdb_prepared_statement prepared_statement, idx_t param_idx, int16_t val) {
	auto value = Value::SMALLINT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_int32(sparcdb_prepared_statement prepared_statement, idx_t param_idx, int32_t val) {
	auto value = Value::INTEGER(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_int64(sparcdb_prepared_statement prepared_statement, idx_t param_idx, int64_t val) {
	auto value = Value::BIGINT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

static hugeint_t sparcdb_internal_hugeint(sparcdb_hugeint val) {
	hugeint_t internal;
	internal.lower = val.lower;
	internal.upper = val.upper;
	return internal;
}

static uhugeint_t sparcdb_internal_uhugeint(sparcdb_uhugeint val) {
	uhugeint_t internal;
	internal.lower = val.lower;
	internal.upper = val.upper;
	return internal;
}

sparcdb_state sparcdb_bind_hugeint(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_hugeint val) {
	auto value = Value::HUGEINT(sparcdb_internal_hugeint(val));
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_uhugeint(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_uhugeint val) {
	auto value = Value::UHUGEINT(sparcdb_internal_uhugeint(val));
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_uint8(sparcdb_prepared_statement prepared_statement, idx_t param_idx, uint8_t val) {
	auto value = Value::UTINYINT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_uint16(sparcdb_prepared_statement prepared_statement, idx_t param_idx, uint16_t val) {
	auto value = Value::USMALLINT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_uint32(sparcdb_prepared_statement prepared_statement, idx_t param_idx, uint32_t val) {
	auto value = Value::UINTEGER(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_uint64(sparcdb_prepared_statement prepared_statement, idx_t param_idx, uint64_t val) {
	auto value = Value::UBIGINT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_float(sparcdb_prepared_statement prepared_statement, idx_t param_idx, float val) {
	auto value = Value::FLOAT(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_double(sparcdb_prepared_statement prepared_statement, idx_t param_idx, double val) {
	auto value = Value::DOUBLE(val);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_date(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_date val) {
	auto value = Value::DATE(date_t(val.days));
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_time(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_time val) {
	auto value = Value::TIME(dtime_t(val.micros));
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_timestamp(sparcdb_prepared_statement prepared_statement, idx_t param_idx,
                                   sparcdb_timestamp val) {
	auto value = Value::TIMESTAMP(timestamp_t(val.micros));
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_timestamp_tz(sparcdb_prepared_statement prepared_statement, idx_t param_idx,
                                      sparcdb_timestamp val) {
	auto value = Value::TIMESTAMPTZ(sparcdb::timestamp_tz_t(val.micros));
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_interval(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_interval val) {
	auto value = Value::INTERVAL(val.months, val.days, val.micros);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_varchar(sparcdb_prepared_statement prepared_statement, idx_t param_idx, const char *val) {
	try {
		auto value = Value(val);
		return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
	} catch (...) {
		return SparcDBError;
	}
}

sparcdb_state sparcdb_bind_varchar_length(sparcdb_prepared_statement prepared_statement, idx_t param_idx, const char *val,
                                        idx_t length) {
	try {
		auto value = Value(std::string(val, length));
		return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
	} catch (...) {
		return SparcDBError;
	}
}

sparcdb_state sparcdb_bind_decimal(sparcdb_prepared_statement prepared_statement, idx_t param_idx, sparcdb_decimal val) {
	auto hugeint_val = sparcdb_internal_hugeint(val.value);
	if (val.width > sparcdb::Decimal::MAX_WIDTH_INT64) {
		auto value = Value::DECIMAL(hugeint_val, val.width, val.scale);
		return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
	}
	auto value = hugeint_val.lower;
	auto sparc_val = Value::DECIMAL((int64_t)value, val.width, val.scale);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&sparc_val);
}

sparcdb_state sparcdb_bind_blob(sparcdb_prepared_statement prepared_statement, idx_t param_idx, const void *data,
                              idx_t length) {
	auto value = Value::BLOB(sparcdb::const_data_ptr_cast(data), length);
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_bind_null(sparcdb_prepared_statement prepared_statement, idx_t param_idx) {
	auto value = Value();
	return sparcdb_bind_value(prepared_statement, param_idx, (sparcdb_value)&value);
}

sparcdb_state sparcdb_execute_prepared(sparcdb_prepared_statement prepared_statement, sparcdb_result *out_result) {
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return SparcDBError;
	}

	sparcdb::unique_ptr<sparcdb::QueryResult> result;
	try {
		result = wrapper->statement->Execute(wrapper->values, false);
	} catch (...) {
		return SparcDBError;
	}
	return SparcDBTranslateResult(std::move(result), out_result);
}

sparcdb_state sparcdb_execute_prepared_streaming(sparcdb_prepared_statement prepared_statement,
                                               sparcdb_result *out_result) {
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	if (!wrapper || !wrapper->statement || wrapper->statement->HasError()) {
		return SparcDBError;
	}

	auto result = wrapper->statement->Execute(wrapper->values, true);
	return SparcDBTranslateResult(std::move(result), out_result);
}

sparcdb_statement_type sparcdb_prepared_statement_type(sparcdb_prepared_statement statement) {
	if (!statement) {
		return SPARCDB_STATEMENT_TYPE_INVALID;
	}
	auto stmt = reinterpret_cast<PreparedStatementWrapper *>(statement);

	return StatementTypeToC(stmt->statement->GetStatementType());
}

template <class T>
void sparcdb_destroy(void **wrapper) {
	if (!wrapper) {
		return;
	}

	auto casted = (T *)*wrapper;
	if (casted) {
		delete casted;
	}
	*wrapper = nullptr;
}

void sparcdb_destroy_extracted(sparcdb_extracted_statements *extracted_statements) {
	sparcdb_destroy<ExtractStatementsWrapper>(reinterpret_cast<void **>(extracted_statements));
}

void sparcdb_destroy_prepare(sparcdb_prepared_statement *prepared_statement) {
	sparcdb_destroy<PreparedStatementWrapper>(reinterpret_cast<void **>(prepared_statement));
}
