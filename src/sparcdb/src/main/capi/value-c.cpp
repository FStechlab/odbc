#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/types/date.hpp"
#include "sparcdb/common/types/time.hpp"
#include "sparcdb/common/types/timestamp.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/common/uhugeint.hpp"

#include "sparcdb/main/capi/cast/generic.hpp"

#include <cstring>

using sparcdb::date_t;
using sparcdb::dtime_t;
using sparcdb::FetchDefaultValue;
using sparcdb::GetInternalCValue;
using sparcdb::hugeint_t;
using sparcdb::interval_t;
using sparcdb::StringCast;
using sparcdb::timestamp_t;
using sparcdb::ToCStringCastWrapper;
using sparcdb::uhugeint_t;
using sparcdb::UnsafeFetch;

bool sparcdb_value_boolean(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<bool>(result, col, row);
}

int8_t sparcdb_value_int8(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<int8_t>(result, col, row);
}

int16_t sparcdb_value_int16(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<int16_t>(result, col, row);
}

int32_t sparcdb_value_int32(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<int32_t>(result, col, row);
}

int64_t sparcdb_value_int64(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<int64_t>(result, col, row);
}

static bool ResultIsDecimal(sparcdb_result *result, idx_t col) {
	if (!result) {
		return false;
	}
	if (!result->internal_data) {
		return false;
	}
	auto result_data = (sparcdb::SparcDBResultData *)result->internal_data;
	auto &query_result = result_data->result;
	auto &source_type = query_result->types[col];
	return source_type.id() == sparcdb::LogicalTypeId::DECIMAL;
}

sparcdb_decimal sparcdb_value_decimal(sparcdb_result *result, idx_t col, idx_t row) {
	if (!CanFetchValue(result, col, row) || !ResultIsDecimal(result, col)) {
		return FetchDefaultValue::Operation<sparcdb_decimal>();
	}

	return GetInternalCValue<sparcdb_decimal>(result, col, row);
}

sparcdb_hugeint sparcdb_value_hugeint(sparcdb_result *result, idx_t col, idx_t row) {
	sparcdb_hugeint result_value;
	auto internal_value = GetInternalCValue<hugeint_t>(result, col, row);
	result_value.lower = internal_value.lower;
	result_value.upper = internal_value.upper;
	return result_value;
}

sparcdb_uhugeint sparcdb_value_uhugeint(sparcdb_result *result, idx_t col, idx_t row) {
	sparcdb_uhugeint result_value;
	auto internal_value = GetInternalCValue<uhugeint_t>(result, col, row);
	result_value.lower = internal_value.lower;
	result_value.upper = internal_value.upper;
	return result_value;
}

uint8_t sparcdb_value_uint8(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<uint8_t>(result, col, row);
}

uint16_t sparcdb_value_uint16(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<uint16_t>(result, col, row);
}

uint32_t sparcdb_value_uint32(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<uint32_t>(result, col, row);
}

uint64_t sparcdb_value_uint64(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<uint64_t>(result, col, row);
}

float sparcdb_value_float(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<float>(result, col, row);
}

double sparcdb_value_double(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<double>(result, col, row);
}

sparcdb_date sparcdb_value_date(sparcdb_result *result, idx_t col, idx_t row) {
	sparcdb_date result_value;
	result_value.days = GetInternalCValue<date_t>(result, col, row).days;
	return result_value;
}

sparcdb_time sparcdb_value_time(sparcdb_result *result, idx_t col, idx_t row) {
	sparcdb_time result_value;
	result_value.micros = GetInternalCValue<dtime_t>(result, col, row).micros;
	return result_value;
}

sparcdb_timestamp sparcdb_value_timestamp(sparcdb_result *result, idx_t col, idx_t row) {
	sparcdb_timestamp result_value;
	result_value.micros = GetInternalCValue<timestamp_t>(result, col, row).value;
	return result_value;
}

sparcdb_interval sparcdb_value_interval(sparcdb_result *result, idx_t col, idx_t row) {
	sparcdb_interval result_value;
	auto ival = GetInternalCValue<interval_t>(result, col, row);
	result_value.months = ival.months;
	result_value.days = ival.days;
	result_value.micros = ival.micros;
	return result_value;
}

char *sparcdb_value_varchar(sparcdb_result *result, idx_t col, idx_t row) {
	return sparcdb_value_string(result, col, row).data;
}

sparcdb_string sparcdb_value_string(sparcdb_result *result, idx_t col, idx_t row) {
	return GetInternalCValue<sparcdb_string, ToCStringCastWrapper<StringCast>>(result, col, row);
}

char *sparcdb_value_varchar_internal(sparcdb_result *result, idx_t col, idx_t row) {
	return sparcdb_value_string_internal(result, col, row).data;
}

sparcdb_string sparcdb_value_string_internal(sparcdb_result *result, idx_t col, idx_t row) {
	if (!CanFetchValue(result, col, row)) {
		return FetchDefaultValue::Operation<sparcdb_string>();
	}
	if (sparcdb_column_type(result, col) != SPARCDB_TYPE_VARCHAR) {
		return FetchDefaultValue::Operation<sparcdb_string>();
	}
	// FIXME: this obviously does not work when there are null bytes in the string
	// we need to remove the deprecated C result materialization to get that to work correctly
	// since the deprecated C result materialization stores strings as null-terminated
	sparcdb_string res;
	res.data = UnsafeFetch<char *>(result, col, row);
	res.size = strlen(res.data);
	return res;
}

sparcdb_blob sparcdb_value_blob(sparcdb_result *result, idx_t col, idx_t row) {
	if (CanFetchValue(result, col, row) && result->deprecated_columns[col].deprecated_type == SPARCDB_TYPE_BLOB) {
		auto internal_result = UnsafeFetch<sparcdb_blob>(result, col, row);

		sparcdb_blob result_blob;
		result_blob.data = malloc(internal_result.size);
		result_blob.size = internal_result.size;
		memcpy(result_blob.data, internal_result.data, internal_result.size);
		return result_blob;
	}
	return FetchDefaultValue::Operation<sparcdb_blob>();
}

bool sparcdb_value_is_null(sparcdb_result *result, idx_t col, idx_t row) {
	if (!CanUseDeprecatedFetch(result, col, row)) {
		return false;
	}
	return result->deprecated_columns[col].deprecated_nullmask[row];
}
