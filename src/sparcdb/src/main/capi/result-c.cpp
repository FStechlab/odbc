#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/types/timestamp.hpp"
#include "sparcdb/common/allocator.hpp"

namespace sparcdb {

struct CBaseConverter {
	template <class DST>
	static void NullConvert(DST &target) {
	}
};
struct CStandardConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		return input;
	}
};

struct CStringConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		auto result = char_ptr_cast(sparcdb_malloc(input.GetSize() + 1));
		assert(result);
		memcpy((void *)result, input.GetData(), input.GetSize());
		auto write_arr = char_ptr_cast(result);
		write_arr[input.GetSize()] = '\0';
		return result;
	}

	template <class DST>
	static void NullConvert(DST &target) {
		target = nullptr;
	}
};

struct CBlobConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		sparcdb_blob result;
		result.data = char_ptr_cast(sparcdb_malloc(input.GetSize()));
		result.size = input.GetSize();
		assert(result.data);
		memcpy(result.data, input.GetData(), input.GetSize());
		return result;
	}

	template <class DST>
	static void NullConvert(DST &target) {
		target.data = nullptr;
		target.size = 0;
	}
};

struct CTimestampMsConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		if (!Timestamp::IsFinite(input)) {
			return input;
		}
		return Timestamp::FromEpochMs(input.value);
	}
};

struct CTimestampNsConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		if (!Timestamp::IsFinite(input)) {
			return input;
		}
		return Timestamp::FromEpochNanoSeconds(input.value);
	}
};

struct CTimestampSecConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		if (!Timestamp::IsFinite(input)) {
			return input;
		}
		return Timestamp::FromEpochSeconds(input.value);
	}
};

struct CHugeintConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		sparcdb_hugeint result;
		result.lower = input.lower;
		result.upper = input.upper;
		return result;
	}
};

struct CUhugeintConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		sparcdb_uhugeint result;
		result.lower = input.lower;
		result.upper = input.upper;
		return result;
	}
};

struct CIntervalConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		sparcdb_interval result;
		result.days = input.days;
		result.months = input.months;
		result.micros = input.micros;
		return result;
	}
};

template <class T>
struct CDecimalConverter : public CBaseConverter {
	template <class SRC, class DST>
	static DST Convert(SRC input) {
		sparcdb_hugeint result;
		result.lower = static_cast<uint64_t>(input);
		result.upper = 0;
		return result;
	}
};

template <class SRC, class DST = SRC, class OP = CStandardConverter>
void WriteData(sparcdb_column *column, ColumnDataCollection &source, const vector<column_t> &column_ids) {
	idx_t row = 0;
	auto target = (DST *)column->deprecated_data;
	for (auto &input : source.Chunks(column_ids)) {
		auto source = FlatVector::GetData<SRC>(input.data[0]);
		auto &mask = FlatVector::Validity(input.data[0]);

		for (idx_t k = 0; k < input.size(); k++, row++) {
			if (!mask.RowIsValid(k)) {
				OP::template NullConvert<DST>(target[row]);
			} else {
				target[row] = OP::template Convert<SRC, DST>(source[k]);
			}
		}
	}
}

sparcdb_state deprecated_sparcdb_translate_column(MaterializedQueryResult &result, sparcdb_column *column, idx_t col) {
	D_ASSERT(!result.HasError());
	auto &collection = result.Collection();
	idx_t row_count = collection.Count();
	column->deprecated_nullmask = (bool *)sparcdb_malloc(sizeof(bool) * collection.Count());

	auto type_size = GetCTypeSize(column->deprecated_type);
	if (type_size == 0) {
		for (idx_t row_id = 0; row_id < row_count; row_id++) {
			column->deprecated_nullmask[row_id] = false;
		}
		// Unsupported type, e.g., a LIST. By returning SparcDBSuccess here,
		// we allow filling other columns, and return NULL for all unsupported types.
		return SparcDBSuccess;
	}

	column->deprecated_data = sparcdb_malloc(type_size * row_count);
	if (!column->deprecated_nullmask || !column->deprecated_data) { // LCOV_EXCL_START
		// malloc failure
		return SparcDBError;
	} // LCOV_EXCL_STOP

	vector<column_t> column_ids {col};
	// first convert the nullmask
	{
		idx_t row = 0;
		for (auto &input : collection.Chunks(column_ids)) {
			for (idx_t k = 0; k < input.size(); k++) {
				column->deprecated_nullmask[row++] = FlatVector::IsNull(input.data[0], k);
			}
		}
	}
	// then write the data
	switch (result.types[col].id()) {
	case LogicalTypeId::BOOLEAN:
		WriteData<bool>(column, collection, column_ids);
		break;
	case LogicalTypeId::TINYINT:
		WriteData<int8_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::SMALLINT:
		WriteData<int16_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::INTEGER:
		WriteData<int32_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::BIGINT:
		WriteData<int64_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::UTINYINT:
		WriteData<uint8_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::USMALLINT:
		WriteData<uint16_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::UINTEGER:
		WriteData<uint32_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::UBIGINT:
		WriteData<uint64_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::FLOAT:
		WriteData<float>(column, collection, column_ids);
		break;
	case LogicalTypeId::DOUBLE:
		WriteData<double>(column, collection, column_ids);
		break;
	case LogicalTypeId::DATE:
		WriteData<date_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::TIME:
		WriteData<dtime_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::TIME_TZ:
		WriteData<dtime_tz_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::TIMESTAMP:
	case LogicalTypeId::TIMESTAMP_TZ:
		WriteData<timestamp_t>(column, collection, column_ids);
		break;
	case LogicalTypeId::VARCHAR: {
		WriteData<string_t, const char *, CStringConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::BLOB: {
		WriteData<string_t, sparcdb_blob, CBlobConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::TIMESTAMP_NS: {
		WriteData<timestamp_t, timestamp_t, CTimestampNsConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::TIMESTAMP_MS: {
		WriteData<timestamp_t, timestamp_t, CTimestampMsConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::TIMESTAMP_SEC: {
		WriteData<timestamp_t, timestamp_t, CTimestampSecConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::HUGEINT: {
		WriteData<hugeint_t, sparcdb_hugeint, CHugeintConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::UHUGEINT: {
		WriteData<uhugeint_t, sparcdb_uhugeint, CUhugeintConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::INTERVAL: {
		WriteData<interval_t, sparcdb_interval, CIntervalConverter>(column, collection, column_ids);
		break;
	}
	case LogicalTypeId::DECIMAL: {
		// get data
		switch (result.types[col].InternalType()) {
		case PhysicalType::INT16: {
			WriteData<int16_t, sparcdb_hugeint, CDecimalConverter<int16_t>>(column, collection, column_ids);
			break;
		}
		case PhysicalType::INT32: {
			WriteData<int32_t, sparcdb_hugeint, CDecimalConverter<int32_t>>(column, collection, column_ids);
			break;
		}
		case PhysicalType::INT64: {
			WriteData<int64_t, sparcdb_hugeint, CDecimalConverter<int64_t>>(column, collection, column_ids);
			break;
		}
		case PhysicalType::INT128: {
			WriteData<hugeint_t, sparcdb_hugeint, CHugeintConverter>(column, collection, column_ids);
			break;
		}
		default:
			throw std::runtime_error("Unsupported physical type for Decimal" +
			                         TypeIdToString(result.types[col].InternalType()));
		}
		break;
	}
	default: // LCOV_EXCL_START
		return SparcDBError;
	} // LCOV_EXCL_STOP
	return SparcDBSuccess;
}

sparcdb_state SparcDBTranslateResult(unique_ptr<QueryResult> result_p, sparcdb_result *out) {
	auto &result = *result_p;
	D_ASSERT(result_p);
	if (!out) {
		// no result to write to, only return the status
		return !result.HasError() ? SparcDBSuccess : SparcDBError;
	}

	memset(out, 0, sizeof(sparcdb_result));

	// initialize the result_data object
	auto result_data = new SparcDBResultData();
	result_data->result = std::move(result_p);
	result_data->result_set_type = CAPIResultSetType::CAPI_RESULT_TYPE_NONE;
	out->internal_data = result_data;

	if (result.HasError()) {
		// write the error message
		out->deprecated_error_message = (char *)result.GetError().c_str(); // NOLINT
		return SparcDBError;
	}
	// copy the data
	// first write the metadata
	out->deprecated_column_count = result.ColumnCount();
	out->deprecated_rows_changed = 0;
	return SparcDBSuccess;
}

bool DeprecatedMaterializeResult(sparcdb_result *result) {
	if (!result) {
		return false;
	}
	auto result_data = reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data);
	if (result_data->result->HasError()) {
		return false;
	}
	if (result_data->result_set_type == CAPIResultSetType::CAPI_RESULT_TYPE_DEPRECATED) {
		// already materialized into deprecated result format
		return true;
	}
	if (result_data->result_set_type == CAPIResultSetType::CAPI_RESULT_TYPE_MATERIALIZED) {
		// already used as a new result set
		return false;
	}
	if (result_data->result_set_type == CAPIResultSetType::CAPI_RESULT_TYPE_STREAMING) {
		// already used as a streaming result
		return false;
	}
	// materialize as deprecated result set
	result_data->result_set_type = CAPIResultSetType::CAPI_RESULT_TYPE_DEPRECATED;
	auto column_count = result_data->result->ColumnCount();
	result->deprecated_columns = (sparcdb_column *)sparcdb_malloc(sizeof(sparcdb_column) * column_count);
	if (!result->deprecated_columns) { // LCOV_EXCL_START
		// malloc failure
		return SparcDBError;
	} // LCOV_EXCL_STOP

	if (result_data->result->type == QueryResultType::STREAM_RESULT) {
		// if we are dealing with a stream result, convert it to a materialized result first
		auto &stream_result = (StreamQueryResult &)*result_data->result;
		result_data->result = stream_result.Materialize();
	}
	D_ASSERT(result_data->result->type == QueryResultType::MATERIALIZED_RESULT);
	auto &materialized = reinterpret_cast<MaterializedQueryResult &>(*result_data->result);

	// convert the result to a materialized result
	// zero initialize the columns (so we can cleanly delete it in case a malloc fails)
	memset(result->deprecated_columns, 0, sizeof(sparcdb_column) * column_count);
	for (idx_t i = 0; i < column_count; i++) {
		result->deprecated_columns[i].deprecated_type = ConvertCPPTypeToC(result_data->result->types[i]);
		result->deprecated_columns[i].deprecated_name = (char *)result_data->result->names[i].c_str(); // NOLINT
	}

	result->deprecated_row_count = materialized.RowCount();
	if (result->deprecated_row_count > 0 && materialized.properties.return_type == StatementReturnType::CHANGED_ROWS) {
		// update total changes
		auto row_changes = materialized.GetValue(0, 0);
		if (!row_changes.IsNull() && row_changes.DefaultTryCastAs(LogicalType::BIGINT)) {
			result->deprecated_rows_changed = NumericCast<idx_t>(row_changes.GetValue<int64_t>());
		}
	}

	// Now write the data and skip any unsupported columns.
	for (idx_t col = 0; col < column_count; col++) {
		auto state = deprecated_sparcdb_translate_column(materialized, &result->deprecated_columns[col], col);
		if (state != SparcDBSuccess) {
			return false;
		}
	}
	return true;
}

sparcdb_error_type CAPIErrorType(ExceptionType type) {
	switch (type) {
	case ExceptionType::INVALID:
		return SPARCDB_ERROR_INVALID;
	case ExceptionType::OUT_OF_RANGE:
		return SPARCDB_ERROR_OUT_OF_RANGE;
	case ExceptionType::CONVERSION:
		return SPARCDB_ERROR_CONVERSION;
	case ExceptionType::UNKNOWN_TYPE:
		return SPARCDB_ERROR_UNKNOWN_TYPE;
	case ExceptionType::DECIMAL:
		return SPARCDB_ERROR_DECIMAL;
	case ExceptionType::MISMATCH_TYPE:
		return SPARCDB_ERROR_MISMATCH_TYPE;
	case ExceptionType::DIVIDE_BY_ZERO:
		return SPARCDB_ERROR_DIVIDE_BY_ZERO;
	case ExceptionType::OBJECT_SIZE:
		return SPARCDB_ERROR_OBJECT_SIZE;
	case ExceptionType::INVALID_TYPE:
		return SPARCDB_ERROR_INVALID_TYPE;
	case ExceptionType::SERIALIZATION:
		return SPARCDB_ERROR_SERIALIZATION;
	case ExceptionType::TRANSACTION:
		return SPARCDB_ERROR_TRANSACTION;
	case ExceptionType::NOT_IMPLEMENTED:
		return SPARCDB_ERROR_NOT_IMPLEMENTED;
	case ExceptionType::EXPRESSION:
		return SPARCDB_ERROR_EXPRESSION;
	case ExceptionType::CATALOG:
		return SPARCDB_ERROR_CATALOG;
	case ExceptionType::PARSER:
		return SPARCDB_ERROR_PARSER;
	case ExceptionType::PLANNER:
		return SPARCDB_ERROR_PLANNER;
	case ExceptionType::SCHEDULER:
		return SPARCDB_ERROR_SCHEDULER;
	case ExceptionType::EXECUTOR:
		return SPARCDB_ERROR_EXECUTOR;
	case ExceptionType::CONSTRAINT:
		return SPARCDB_ERROR_CONSTRAINT;
	case ExceptionType::INDEX:
		return SPARCDB_ERROR_INDEX;
	case ExceptionType::STAT:
		return SPARCDB_ERROR_STAT;
	case ExceptionType::CONNECTION:
		return SPARCDB_ERROR_CONNECTION;
	case ExceptionType::SYNTAX:
		return SPARCDB_ERROR_SYNTAX;
	case ExceptionType::SETTINGS:
		return SPARCDB_ERROR_SETTINGS;
	case ExceptionType::BINDER:
		return SPARCDB_ERROR_BINDER;
	case ExceptionType::NETWORK:
		return SPARCDB_ERROR_NETWORK;
	case ExceptionType::OPTIMIZER:
		return SPARCDB_ERROR_OPTIMIZER;
	case ExceptionType::NULL_POINTER:
		return SPARCDB_ERROR_NULL_POINTER;
	case ExceptionType::IO:
		return SPARCDB_ERROR_IO;
	case ExceptionType::INTERRUPT:
		return SPARCDB_ERROR_INTERRUPT;
	case ExceptionType::FATAL:
		return SPARCDB_ERROR_FATAL;
	case ExceptionType::INTERNAL:
		return SPARCDB_ERROR_INTERNAL;
	case ExceptionType::INVALID_INPUT:
		return SPARCDB_ERROR_INVALID_INPUT;
	case ExceptionType::OUT_OF_MEMORY:
		return SPARCDB_ERROR_OUT_OF_MEMORY;
	case ExceptionType::PERMISSION:
		return SPARCDB_ERROR_PERMISSION;
	case ExceptionType::PARAMETER_NOT_RESOLVED:
		return SPARCDB_ERROR_PARAMETER_NOT_RESOLVED;
	case ExceptionType::PARAMETER_NOT_ALLOWED:
		return SPARCDB_ERROR_PARAMETER_NOT_ALLOWED;
	case ExceptionType::DEPENDENCY:
		return SPARCDB_ERROR_DEPENDENCY;
	case ExceptionType::HTTP:
		return SPARCDB_ERROR_HTTP;
	case ExceptionType::MISSING_EXTENSION:
		return SPARCDB_ERROR_MISSING_EXTENSION;
	case ExceptionType::AUTOLOAD:
		return SPARCDB_ERROR_AUTOLOAD;
	case ExceptionType::SEQUENCE:
		return SPARCDB_ERROR_SEQUENCE;
	case ExceptionType::INVALID_CONFIGURATION:
		return SPARCDB_INVALID_CONFIGURATION;
	}
	return SPARCDB_ERROR_INVALID;
}

} // namespace sparcdb

static void SparcdbDestroyColumn(sparcdb_column column, idx_t count) {
	if (column.deprecated_data) {
		if (column.deprecated_type == SPARCDB_TYPE_VARCHAR) {
			// varchar, delete individual strings
			auto data = reinterpret_cast<char **>(column.deprecated_data);
			for (idx_t i = 0; i < count; i++) {
				if (data[i]) {
					sparcdb_free(data[i]);
				}
			}
		} else if (column.deprecated_type == SPARCDB_TYPE_BLOB) {
			// blob, delete individual blobs
			auto data = reinterpret_cast<sparcdb_blob *>(column.deprecated_data);
			for (idx_t i = 0; i < count; i++) {
				if (data[i].data) {
					sparcdb_free((void *)data[i].data);
				}
			}
		}
		sparcdb_free(column.deprecated_data);
	}
	if (column.deprecated_nullmask) {
		sparcdb_free(column.deprecated_nullmask);
	}
}

void sparcdb_destroy_result(sparcdb_result *result) {
	if (result->deprecated_columns) {
		for (idx_t i = 0; i < result->deprecated_column_count; i++) {
			SparcdbDestroyColumn(result->deprecated_columns[i], result->deprecated_row_count);
		}
		sparcdb_free(result->deprecated_columns);
	}
	if (result->internal_data) {
		auto result_data = reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data);
		delete result_data;
	}
	memset(result, 0, sizeof(sparcdb_result));
}

const char *sparcdb_column_name(sparcdb_result *result, idx_t col) {
	if (!result || col >= sparcdb_column_count(result)) {
		return nullptr;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	return result_data.result->names[col].c_str();
}

sparcdb_type sparcdb_column_type(sparcdb_result *result, idx_t col) {
	if (!result || col >= sparcdb_column_count(result)) {
		return SPARCDB_TYPE_INVALID;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	return sparcdb::ConvertCPPTypeToC(result_data.result->types[col]);
}

sparcdb_logical_type sparcdb_column_logical_type(sparcdb_result *result, idx_t col) {
	if (!result || col >= sparcdb_column_count(result)) {
		return nullptr;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	return reinterpret_cast<sparcdb_logical_type>(new sparcdb::LogicalType(result_data.result->types[col]));
}

idx_t sparcdb_column_count(sparcdb_result *result) {
	if (!result) {
		return 0;
	}
	if (result->internal_data == NULL) {
		return 0;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	return result_data.result->ColumnCount();
}

idx_t sparcdb_row_count(sparcdb_result *result) {
	if (!result) {
		return 0;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	if (result_data.result->type == sparcdb::QueryResultType::STREAM_RESULT) {
		// We can't know the row count beforehand
		return 0;
	}
	auto &materialized = reinterpret_cast<sparcdb::MaterializedQueryResult &>(*result_data.result);
	return materialized.RowCount();
}

idx_t sparcdb_rows_changed(sparcdb_result *result) {
	if (!result) {
		return 0;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	if (result_data.result_set_type == sparcdb::CAPIResultSetType::CAPI_RESULT_TYPE_DEPRECATED) {
		// not a materialized result
		return result->deprecated_rows_changed;
	}
	auto &materialized = reinterpret_cast<sparcdb::MaterializedQueryResult &>(*result_data.result);
	if (materialized.properties.return_type != sparcdb::StatementReturnType::CHANGED_ROWS) {
		// we can only use this function for CHANGED_ROWS result types
		return 0;
	}
	if (materialized.RowCount() != 1 || materialized.ColumnCount() != 1) {
		// CHANGED_ROWS should return exactly one row
		return 0;
	}
	return materialized.GetValue(0, 0).GetValue<uint64_t>();
}

void *sparcdb_column_data(sparcdb_result *result, idx_t col) {
	if (!result || col >= result->deprecated_column_count) {
		return nullptr;
	}
	if (!sparcdb::DeprecatedMaterializeResult(result)) {
		return nullptr;
	}
	return result->deprecated_columns[col].deprecated_data;
}

bool *sparcdb_nullmask_data(sparcdb_result *result, idx_t col) {
	if (!result || col >= result->deprecated_column_count) {
		return nullptr;
	}
	if (!sparcdb::DeprecatedMaterializeResult(result)) {
		return nullptr;
	}
	return result->deprecated_columns[col].deprecated_nullmask;
}

const char *sparcdb_result_error(sparcdb_result *result) {
	if (!result || !result->internal_data) {
		return nullptr;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	return !result_data.result->HasError() ? nullptr : result_data.result->GetError().c_str();
}

sparcdb_error_type sparcdb_result_error_type(sparcdb_result *result) {
	if (!result || !result->internal_data) {
		return SPARCDB_ERROR_INVALID;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result->internal_data));
	if (!result_data.result->HasError()) {
		return SPARCDB_ERROR_INVALID;
	}
	return sparcdb::CAPIErrorType(result_data.result->GetErrorType());
}

idx_t sparcdb_result_chunk_count(sparcdb_result result) {
	if (!result.internal_data) {
		return 0;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result.internal_data));
	if (result_data.result_set_type == sparcdb::CAPIResultSetType::CAPI_RESULT_TYPE_DEPRECATED) {
		return 0;
	}
	if (result_data.result->type != sparcdb::QueryResultType::MATERIALIZED_RESULT) {
		// Can't know beforehand how many chunks are returned.
		return 0;
	}
	auto &materialized = reinterpret_cast<sparcdb::MaterializedQueryResult &>(*result_data.result);
	return materialized.Collection().ChunkCount();
}

sparcdb_data_chunk sparcdb_result_get_chunk(sparcdb_result result, idx_t chunk_idx) {
	if (!result.internal_data) {
		return nullptr;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result.internal_data));
	if (result_data.result_set_type == sparcdb::CAPIResultSetType::CAPI_RESULT_TYPE_DEPRECATED) {
		return nullptr;
	}
	if (result_data.result->type != sparcdb::QueryResultType::MATERIALIZED_RESULT) {
		// This API is only supported for materialized query results
		return nullptr;
	}
	result_data.result_set_type = sparcdb::CAPIResultSetType::CAPI_RESULT_TYPE_MATERIALIZED;
	auto &materialized = reinterpret_cast<sparcdb::MaterializedQueryResult &>(*result_data.result);
	auto &collection = materialized.Collection();
	if (chunk_idx >= collection.ChunkCount()) {
		return nullptr;
	}
	auto chunk = sparcdb::make_uniq<sparcdb::DataChunk>();
	chunk->Initialize(sparcdb::Allocator::DefaultAllocator(), collection.Types());
	collection.FetchChunk(chunk_idx, *chunk);
	return reinterpret_cast<sparcdb_data_chunk>(chunk.release());
}

bool sparcdb_result_is_streaming(sparcdb_result result) {
	if (!result.internal_data) {
		return false;
	}
	if (sparcdb_result_error(&result) != nullptr) {
		return false;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result.internal_data));
	return result_data.result->type == sparcdb::QueryResultType::STREAM_RESULT;
}

sparcdb_result_type sparcdb_result_return_type(sparcdb_result result) {
	if (!result.internal_data || sparcdb_result_error(&result) != nullptr) {
		return SPARCDB_RESULT_TYPE_INVALID;
	}
	auto &result_data = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result.internal_data));
	switch (result_data.result->properties.return_type) {
	case sparcdb::StatementReturnType::CHANGED_ROWS:
		return SPARCDB_RESULT_TYPE_CHANGED_ROWS;
	case sparcdb::StatementReturnType::NOTHING:
		return SPARCDB_RESULT_TYPE_NOTHING;
	case sparcdb::StatementReturnType::QUERY_RESULT:
		return SPARCDB_RESULT_TYPE_QUERY_RESULT;
	default:
		return SPARCDB_RESULT_TYPE_INVALID;
	}
}

sparcdb_statement_type sparcdb_result_statement_type(sparcdb_result result) {
	if (!result.internal_data || sparcdb_result_error(&result) != nullptr) {
		return SPARCDB_STATEMENT_TYPE_INVALID;
	}
	auto &pres = *(reinterpret_cast<sparcdb::SparcDBResultData *>(result.internal_data));

	return StatementTypeToC(pres.result->statement_type);
}
