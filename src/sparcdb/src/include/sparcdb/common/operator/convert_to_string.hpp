//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/operator/convert_to_string.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/common/type_util.hpp"
#include "sparcdb/common/exception.hpp"

namespace sparcdb {

struct ConvertToString {
	template <class SRC>
	static inline string Operation(SRC input) {
		throw InternalException("Unrecognized type for ConvertToString %s", GetTypeId<SRC>());
	}
};

template <>
SPARCDB_API string ConvertToString::Operation(bool input);
template <>
SPARCDB_API string ConvertToString::Operation(int8_t input);
template <>
SPARCDB_API string ConvertToString::Operation(int16_t input);
template <>
SPARCDB_API string ConvertToString::Operation(int32_t input);
template <>
SPARCDB_API string ConvertToString::Operation(int64_t input);
template <>
SPARCDB_API string ConvertToString::Operation(uint8_t input);
template <>
SPARCDB_API string ConvertToString::Operation(uint16_t input);
template <>
SPARCDB_API string ConvertToString::Operation(uint32_t input);
template <>
SPARCDB_API string ConvertToString::Operation(uint64_t input);
template <>
SPARCDB_API string ConvertToString::Operation(hugeint_t input);
template <>
SPARCDB_API string ConvertToString::Operation(uhugeint_t input);
template <>
SPARCDB_API string ConvertToString::Operation(float input);
template <>
SPARCDB_API string ConvertToString::Operation(double input);
template <>
SPARCDB_API string ConvertToString::Operation(interval_t input);
template <>
SPARCDB_API string ConvertToString::Operation(date_t input);
template <>
SPARCDB_API string ConvertToString::Operation(dtime_t input);
template <>
SPARCDB_API string ConvertToString::Operation(timestamp_t input);
template <>
SPARCDB_API string ConvertToString::Operation(string_t input);

} // namespace sparcdb
