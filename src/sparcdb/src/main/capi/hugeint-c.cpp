#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/types/hugeint.hpp"
#include "sparcdb/common/types/uhugeint.hpp"
#include "sparcdb/common/types/decimal.hpp"
#include "sparcdb/common/operator/decimal_cast_operators.hpp"
#include "sparcdb/main/capi/cast/utils.hpp"
#include "sparcdb/main/capi/cast/to_decimal.hpp"

using sparcdb::Hugeint;
using sparcdb::hugeint_t;
using sparcdb::Uhugeint;
using sparcdb::uhugeint_t;
using sparcdb::Value;

double sparcdb_hugeint_to_double(sparcdb_hugeint val) {
	hugeint_t internal;
	internal.lower = val.lower;
	internal.upper = val.upper;
	return Hugeint::Cast<double>(internal);
}

double sparcdb_uhugeint_to_double(sparcdb_uhugeint val) {
	uhugeint_t internal;
	internal.lower = val.lower;
	internal.upper = val.upper;
	return Uhugeint::Cast<double>(internal);
}

static sparcdb_decimal to_decimal_cast(double val, uint8_t width, uint8_t scale) {
	if (width > sparcdb::Decimal::MAX_WIDTH_INT64) {
		return sparcdb::TryCastToDecimalCInternal<double, sparcdb::ToCDecimalCastWrapper<hugeint_t>>(val, width, scale);
	}
	if (width > sparcdb::Decimal::MAX_WIDTH_INT32) {
		return sparcdb::TryCastToDecimalCInternal<double, sparcdb::ToCDecimalCastWrapper<int64_t>>(val, width, scale);
	}
	if (width > sparcdb::Decimal::MAX_WIDTH_INT16) {
		return sparcdb::TryCastToDecimalCInternal<double, sparcdb::ToCDecimalCastWrapper<int32_t>>(val, width, scale);
	}
	return sparcdb::TryCastToDecimalCInternal<double, sparcdb::ToCDecimalCastWrapper<int16_t>>(val, width, scale);
}

sparcdb_decimal sparcdb_double_to_decimal(double val, uint8_t width, uint8_t scale) {
	if (scale > width || width > sparcdb::Decimal::MAX_WIDTH_INT128) {
		return sparcdb::FetchDefaultValue::Operation<sparcdb_decimal>();
	}
	return to_decimal_cast(val, width, scale);
}

sparcdb_hugeint sparcdb_double_to_hugeint(double val) {
	hugeint_t internal_result;
	if (!Value::DoubleIsFinite(val) || !Hugeint::TryConvert<double>(val, internal_result)) {
		internal_result.lower = 0;
		internal_result.upper = 0;
	}

	sparcdb_hugeint result;
	result.lower = internal_result.lower;
	result.upper = internal_result.upper;
	return result;
}

sparcdb_uhugeint sparcdb_double_to_uhugeint(double val) {
	uhugeint_t internal_result;
	if (!Value::DoubleIsFinite(val) || !Uhugeint::TryConvert<double>(val, internal_result)) {
		internal_result.lower = 0;
		internal_result.upper = 0;
	}

	sparcdb_uhugeint result;
	result.lower = internal_result.lower;
	result.upper = internal_result.upper;
	return result;
}

double sparcdb_decimal_to_double(sparcdb_decimal val) {
	double result;
	hugeint_t value;
	value.lower = val.value.lower;
	value.upper = val.value.upper;
	sparcdb::CastParameters parameters;
	sparcdb::TryCastFromDecimal::Operation<hugeint_t, double>(value, result, parameters, val.width, val.scale);
	return result;
}
