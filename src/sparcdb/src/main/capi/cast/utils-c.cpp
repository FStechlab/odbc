#include "sparcdb/main/capi/cast/utils.hpp"

namespace sparcdb {

template <>
sparcdb_decimal FetchDefaultValue::Operation() {
	sparcdb_decimal result;
	result.scale = 0;
	result.width = 0;
	result.value = {0, 0};
	return result;
}

template <>
date_t FetchDefaultValue::Operation() {
	date_t result;
	result.days = 0;
	return result;
}

template <>
dtime_t FetchDefaultValue::Operation() {
	dtime_t result;
	result.micros = 0;
	return result;
}

template <>
timestamp_t FetchDefaultValue::Operation() {
	timestamp_t result;
	result.value = 0;
	return result;
}

template <>
interval_t FetchDefaultValue::Operation() {
	interval_t result;
	result.months = 0;
	result.days = 0;
	result.micros = 0;
	return result;
}

template <>
char *FetchDefaultValue::Operation() {
	return nullptr;
}

template <>
sparcdb_string FetchDefaultValue::Operation() {
	sparcdb_string result;
	result.data = nullptr;
	result.size = 0;
	return result;
}

template <>
sparcdb_blob FetchDefaultValue::Operation() {
	sparcdb_blob result;
	result.data = nullptr;
	result.size = 0;
	return result;
}

//===--------------------------------------------------------------------===//
// Blob Casts
//===--------------------------------------------------------------------===//

template <>
bool FromCBlobCastWrapper::Operation(sparcdb_blob input, sparcdb_string &result) {
	string_t input_str(const_char_ptr_cast(input.data), UnsafeNumericCast<uint32_t>(input.size));
	return ToCStringCastWrapper<sparcdb::CastFromBlob>::template Operation<string_t, sparcdb_string>(input_str, result);
}

} // namespace sparcdb

bool CanUseDeprecatedFetch(sparcdb_result *result, idx_t col, idx_t row) {
	if (!result) {
		return false;
	}
	if (!sparcdb::DeprecatedMaterializeResult(result)) {
		return false;
	}
	if (col >= result->deprecated_column_count || row >= result->deprecated_row_count) {
		return false;
	}
	return true;
}

bool CanFetchValue(sparcdb_result *result, idx_t col, idx_t row) {
	if (!CanUseDeprecatedFetch(result, col, row)) {
		return false;
	}
	if (result->deprecated_columns[col].deprecated_nullmask[row]) {
		return false;
	}
	return true;
}
