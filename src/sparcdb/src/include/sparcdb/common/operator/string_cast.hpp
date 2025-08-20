//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/operator/string_cast.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/types/string_type.hpp"

namespace sparcdb {

//! StringCast
class Vector;

struct StringCast {
	template <class SRC>
	static inline string_t Operation(SRC input, Vector &result) {
		throw NotImplementedException("Unimplemented type for string cast!");
	}
};

template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(bool input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(int8_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(int16_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(int32_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(int64_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(uint8_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(uint16_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(uint32_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(uint64_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(hugeint_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(uhugeint_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(float input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(double input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(interval_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(sparcdb::string_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(date_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(dtime_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(timestamp_t input, Vector &result);
template <>
SPARCDB_API sparcdb::string_t StringCast::Operation(timestamp_ns_t input, Vector &result);

//! Temporary casting for Time Zone types. TODO: turn casting into functions.
struct StringCastTZ {
	template <typename SRC>
	static inline string_t Operation(SRC input, Vector &vector) {
		return StringCast::Operation(input, vector);
	}
};

template <>
sparcdb::string_t StringCastTZ::Operation(date_t input, Vector &result);
template <>
sparcdb::string_t StringCastTZ::Operation(dtime_tz_t input, Vector &result);
template <>
sparcdb::string_t StringCastTZ::Operation(timestamp_t input, Vector &result);

} // namespace sparcdb
