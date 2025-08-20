#include "sparcdb/main/capi/capi_internal.hpp"

namespace sparcdb {

LogicalTypeId ConvertCTypeToCPP(sparcdb_type c_type) {
	switch (c_type) {
	case SPARCDB_TYPE_INVALID:
		return LogicalTypeId::INVALID;
	case SPARCDB_TYPE_BOOLEAN:
		return LogicalTypeId::BOOLEAN;
	case SPARCDB_TYPE_TINYINT:
		return LogicalTypeId::TINYINT;
	case SPARCDB_TYPE_SMALLINT:
		return LogicalTypeId::SMALLINT;
	case SPARCDB_TYPE_INTEGER:
		return LogicalTypeId::INTEGER;
	case SPARCDB_TYPE_BIGINT:
		return LogicalTypeId::BIGINT;
	case SPARCDB_TYPE_UTINYINT:
		return LogicalTypeId::UTINYINT;
	case SPARCDB_TYPE_USMALLINT:
		return LogicalTypeId::USMALLINT;
	case SPARCDB_TYPE_UINTEGER:
		return LogicalTypeId::UINTEGER;
	case SPARCDB_TYPE_UBIGINT:
		return LogicalTypeId::UBIGINT;
	case SPARCDB_TYPE_FLOAT:
		return LogicalTypeId::FLOAT;
	case SPARCDB_TYPE_DOUBLE:
		return LogicalTypeId::DOUBLE;
	case SPARCDB_TYPE_TIMESTAMP:
		return LogicalTypeId::TIMESTAMP;
	case SPARCDB_TYPE_DATE:
		return LogicalTypeId::DATE;
	case SPARCDB_TYPE_TIME:
		return LogicalTypeId::TIME;
	case SPARCDB_TYPE_INTERVAL:
		return LogicalTypeId::INTERVAL;
	case SPARCDB_TYPE_HUGEINT:
		return LogicalTypeId::HUGEINT;
	case SPARCDB_TYPE_UHUGEINT:
		return LogicalTypeId::UHUGEINT;
	case SPARCDB_TYPE_VARCHAR:
		return LogicalTypeId::VARCHAR;
	case SPARCDB_TYPE_BLOB:
		return LogicalTypeId::BLOB;
	case SPARCDB_TYPE_DECIMAL:
		return LogicalTypeId::DECIMAL;
	case SPARCDB_TYPE_TIMESTAMP_S:
		return LogicalTypeId::TIMESTAMP_SEC;
	case SPARCDB_TYPE_TIMESTAMP_MS:
		return LogicalTypeId::TIMESTAMP_MS;
	case SPARCDB_TYPE_TIMESTAMP_NS:
		return LogicalTypeId::TIMESTAMP_NS;
	case SPARCDB_TYPE_ENUM:
		return LogicalTypeId::ENUM;
	case SPARCDB_TYPE_LIST:
		return LogicalTypeId::LIST;
	case SPARCDB_TYPE_STRUCT:
		return LogicalTypeId::STRUCT;
	case SPARCDB_TYPE_MAP:
		return LogicalTypeId::MAP;
	case SPARCDB_TYPE_ARRAY:
		return LogicalTypeId::ARRAY;
	case SPARCDB_TYPE_UUID:
		return LogicalTypeId::UUID;
	case SPARCDB_TYPE_UNION:
		return LogicalTypeId::UNION;
	case SPARCDB_TYPE_BIT:
		return LogicalTypeId::BIT;
	case SPARCDB_TYPE_TIME_TZ:
		return LogicalTypeId::TIME_TZ;
	case SPARCDB_TYPE_TIMESTAMP_TZ:
		return LogicalTypeId::TIMESTAMP_TZ;
	case SPARCDB_TYPE_ANY:
		return LogicalTypeId::ANY;
	case SPARCDB_TYPE_VARINT:
		return LogicalTypeId::VARINT;
	case SPARCDB_TYPE_SQLNULL:
		return LogicalTypeId::SQLNULL;
	case SPARCDB_TYPE_STRING_LITERAL:
		return LogicalTypeId::STRING_LITERAL;
	case SPARCDB_TYPE_INTEGER_LITERAL:
		return LogicalTypeId::INTEGER_LITERAL;
	default: // LCOV_EXCL_START
		D_ASSERT(0);
		return LogicalTypeId::INVALID;
	} // LCOV_EXCL_STOP
}

sparcdb_type ConvertCPPTypeToC(const LogicalType &sql_type) {
	switch (sql_type.id()) {
	case LogicalTypeId::INVALID:
		return SPARCDB_TYPE_INVALID;
	case LogicalTypeId::BOOLEAN:
		return SPARCDB_TYPE_BOOLEAN;
	case LogicalTypeId::TINYINT:
		return SPARCDB_TYPE_TINYINT;
	case LogicalTypeId::SMALLINT:
		return SPARCDB_TYPE_SMALLINT;
	case LogicalTypeId::INTEGER:
		return SPARCDB_TYPE_INTEGER;
	case LogicalTypeId::BIGINT:
		return SPARCDB_TYPE_BIGINT;
	case LogicalTypeId::UTINYINT:
		return SPARCDB_TYPE_UTINYINT;
	case LogicalTypeId::USMALLINT:
		return SPARCDB_TYPE_USMALLINT;
	case LogicalTypeId::UINTEGER:
		return SPARCDB_TYPE_UINTEGER;
	case LogicalTypeId::UBIGINT:
		return SPARCDB_TYPE_UBIGINT;
	case LogicalTypeId::HUGEINT:
		return SPARCDB_TYPE_HUGEINT;
	case LogicalTypeId::UHUGEINT:
		return SPARCDB_TYPE_UHUGEINT;
	case LogicalTypeId::FLOAT:
		return SPARCDB_TYPE_FLOAT;
	case LogicalTypeId::DOUBLE:
		return SPARCDB_TYPE_DOUBLE;
	case LogicalTypeId::TIMESTAMP:
		return SPARCDB_TYPE_TIMESTAMP;
	case LogicalTypeId::TIMESTAMP_TZ:
		return SPARCDB_TYPE_TIMESTAMP_TZ;
	case LogicalTypeId::TIMESTAMP_SEC:
		return SPARCDB_TYPE_TIMESTAMP_S;
	case LogicalTypeId::TIMESTAMP_MS:
		return SPARCDB_TYPE_TIMESTAMP_MS;
	case LogicalTypeId::TIMESTAMP_NS:
		return SPARCDB_TYPE_TIMESTAMP_NS;
	case LogicalTypeId::DATE:
		return SPARCDB_TYPE_DATE;
	case LogicalTypeId::TIME:
		return SPARCDB_TYPE_TIME;
	case LogicalTypeId::TIME_TZ:
		return SPARCDB_TYPE_TIME_TZ;
	case LogicalTypeId::VARCHAR:
		return SPARCDB_TYPE_VARCHAR;
	case LogicalTypeId::BLOB:
		return SPARCDB_TYPE_BLOB;
	case LogicalTypeId::BIT:
		return SPARCDB_TYPE_BIT;
	case LogicalTypeId::VARINT:
		return SPARCDB_TYPE_VARINT;
	case LogicalTypeId::INTERVAL:
		return SPARCDB_TYPE_INTERVAL;
	case LogicalTypeId::DECIMAL:
		return SPARCDB_TYPE_DECIMAL;
	case LogicalTypeId::ENUM:
		return SPARCDB_TYPE_ENUM;
	case LogicalTypeId::LIST:
		return SPARCDB_TYPE_LIST;
	case LogicalTypeId::STRUCT:
		return SPARCDB_TYPE_STRUCT;
	case LogicalTypeId::MAP:
		return SPARCDB_TYPE_MAP;
	case LogicalTypeId::UNION:
		return SPARCDB_TYPE_UNION;
	case LogicalTypeId::UUID:
		return SPARCDB_TYPE_UUID;
	case LogicalTypeId::ARRAY:
		return SPARCDB_TYPE_ARRAY;
	case LogicalTypeId::ANY:
		return SPARCDB_TYPE_ANY;
	case LogicalTypeId::SQLNULL:
		return SPARCDB_TYPE_SQLNULL;
	case LogicalTypeId::STRING_LITERAL:
		return SPARCDB_TYPE_STRING_LITERAL;
	case LogicalTypeId::INTEGER_LITERAL:
		return SPARCDB_TYPE_INTEGER_LITERAL;
	default: // LCOV_EXCL_START
		D_ASSERT(0);
		return SPARCDB_TYPE_INVALID;
	} // LCOV_EXCL_STOP
}

idx_t GetCTypeSize(sparcdb_type type) {
	switch (type) {
	case SPARCDB_TYPE_BOOLEAN:
		return sizeof(bool);
	case SPARCDB_TYPE_TINYINT:
		return sizeof(int8_t);
	case SPARCDB_TYPE_SMALLINT:
		return sizeof(int16_t);
	case SPARCDB_TYPE_INTEGER:
		return sizeof(int32_t);
	case SPARCDB_TYPE_BIGINT:
		return sizeof(int64_t);
	case SPARCDB_TYPE_UTINYINT:
		return sizeof(uint8_t);
	case SPARCDB_TYPE_USMALLINT:
		return sizeof(uint16_t);
	case SPARCDB_TYPE_UINTEGER:
		return sizeof(uint32_t);
	case SPARCDB_TYPE_UBIGINT:
		return sizeof(uint64_t);
	case SPARCDB_TYPE_UHUGEINT:
	case SPARCDB_TYPE_HUGEINT:
	case SPARCDB_TYPE_UUID:
		return sizeof(sparcdb_hugeint);
	case SPARCDB_TYPE_FLOAT:
		return sizeof(float);
	case SPARCDB_TYPE_DOUBLE:
		return sizeof(double);
	case SPARCDB_TYPE_DATE:
		return sizeof(sparcdb_date);
	case SPARCDB_TYPE_TIME:
		return sizeof(sparcdb_time);
	case SPARCDB_TYPE_TIMESTAMP:
	case SPARCDB_TYPE_TIMESTAMP_TZ:
	case SPARCDB_TYPE_TIMESTAMP_S:
	case SPARCDB_TYPE_TIMESTAMP_MS:
	case SPARCDB_TYPE_TIMESTAMP_NS:
		return sizeof(sparcdb_timestamp);
	case SPARCDB_TYPE_VARCHAR:
		return sizeof(const char *);
	case SPARCDB_TYPE_BLOB:
		return sizeof(sparcdb_blob);
	case SPARCDB_TYPE_INTERVAL:
		return sizeof(sparcdb_interval);
	case SPARCDB_TYPE_DECIMAL:
		return sizeof(sparcdb_hugeint);
	default: // LCOV_EXCL_START
		// Unsupported nested or complex type. Internally, we set the null mask to NULL.
		// This is a deprecated code path. Use the Vector Interface for nested and complex types.
		return 0;
	} // LCOV_EXCL_STOP
}

sparcdb_statement_type StatementTypeToC(sparcdb::StatementType statement_type) {
	switch (statement_type) {
	case sparcdb::StatementType::SELECT_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_SELECT;
	case sparcdb::StatementType::INVALID_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_INVALID;
	case sparcdb::StatementType::INSERT_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_INSERT;
	case sparcdb::StatementType::UPDATE_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_UPDATE;
	case sparcdb::StatementType::EXPLAIN_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_EXPLAIN;
	case sparcdb::StatementType::DELETE_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_DELETE;
	case sparcdb::StatementType::PREPARE_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_PREPARE;
	case sparcdb::StatementType::CREATE_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_CREATE;
	case sparcdb::StatementType::EXECUTE_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_EXECUTE;
	case sparcdb::StatementType::ALTER_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_ALTER;
	case sparcdb::StatementType::TRANSACTION_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_TRANSACTION;
	case sparcdb::StatementType::COPY_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_COPY;
	case sparcdb::StatementType::ANALYZE_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_ANALYZE;
	case sparcdb::StatementType::VARIABLE_SET_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_VARIABLE_SET;
	case sparcdb::StatementType::CREATE_FUNC_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_CREATE_FUNC;
	case sparcdb::StatementType::DROP_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_DROP;
	case sparcdb::StatementType::EXPORT_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_EXPORT;
	case sparcdb::StatementType::PRAGMA_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_PRAGMA;
	case sparcdb::StatementType::VACUUM_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_VACUUM;
	case sparcdb::StatementType::CALL_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_CALL;
	case sparcdb::StatementType::SET_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_SET;
	case sparcdb::StatementType::LOAD_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_LOAD;
	case sparcdb::StatementType::RELATION_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_RELATION;
	case sparcdb::StatementType::EXTENSION_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_EXTENSION;
	case sparcdb::StatementType::LOGICAL_PLAN_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_LOGICAL_PLAN;
	case sparcdb::StatementType::ATTACH_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_ATTACH;
	case sparcdb::StatementType::DETACH_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_DETACH;
	case sparcdb::StatementType::MULTI_STATEMENT:
		return SPARCDB_STATEMENT_TYPE_MULTI;
	default:
		return SPARCDB_STATEMENT_TYPE_INVALID;
	}
}

} // namespace sparcdb

void *sparcdb_malloc(size_t size) {
	return malloc(size);
}

void sparcdb_free(void *ptr) {
	free(ptr);
}

idx_t sparcdb_vector_size() {
	return STANDARD_VECTOR_SIZE;
}

bool sparcdb_string_is_inlined(sparcdb_string_t string_p) {
	static_assert(sizeof(sparcdb_string_t) == sizeof(sparcdb::string_t),
	              "sparcdb_string_t should have the same memory layout as sparcdb::string_t");
	auto &string = *reinterpret_cast<sparcdb::string_t *>(&string_p);
	return string.IsInlined();
}

uint32_t sparcdb_string_t_length(sparcdb_string_t string_p) {
	static_assert(sizeof(sparcdb_string_t) == sizeof(sparcdb::string_t),
	              "sparcdb_string_t should have the same memory layout as sparcdb::string_t");
	auto &string = *reinterpret_cast<sparcdb::string_t *>(&string_p);
	return static_cast<uint32_t>(string.GetSize());
}

const char *sparcdb_string_t_data(sparcdb_string_t *string_p) {
	static_assert(sizeof(sparcdb_string_t) == sizeof(sparcdb::string_t),
	              "sparcdb_string_t should have the same memory layout as sparcdb::string_t");
	auto &string = *reinterpret_cast<sparcdb::string_t *>(string_p);
	return string.GetData();
}
