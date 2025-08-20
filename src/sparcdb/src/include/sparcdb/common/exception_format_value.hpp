//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/exception_format_value.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/string.hpp"
#include "sparcdb/common/hugeint.hpp"

#include <vector>

namespace sparcdb {

// Helper class to support custom overloading
// Escaping " and quoting the value with "
class SQLIdentifier {
public:
	explicit SQLIdentifier(const string &raw_string) : raw_string(raw_string) {
	}

public:
	string raw_string;
};

// Helper class to support custom overloading
// Escaping ' and quoting the value with '
class SQLString {
public:
	explicit SQLString(const string &raw_string) : raw_string(raw_string) {
	}

public:
	string raw_string;
};

enum class PhysicalType : uint8_t;
struct LogicalType;

enum class ExceptionFormatValueType : uint8_t {
	FORMAT_VALUE_TYPE_DOUBLE,
	FORMAT_VALUE_TYPE_INTEGER,
	FORMAT_VALUE_TYPE_STRING
};

struct ExceptionFormatValue {
	SPARCDB_API ExceptionFormatValue(double dbl_val);     // NOLINT
	SPARCDB_API ExceptionFormatValue(int64_t int_val);    // NOLINT
	SPARCDB_API ExceptionFormatValue(string str_val);     // NOLINT
	SPARCDB_API ExceptionFormatValue(hugeint_t hg_val);   // NOLINT
	SPARCDB_API ExceptionFormatValue(uhugeint_t uhg_val); // NOLINT

	ExceptionFormatValueType type;

	double dbl_val = 0;
	int64_t int_val = 0;
	string str_val;

public:
	template <class T>
	static ExceptionFormatValue CreateFormatValue(T value) {
		return int64_t(value);
	}
	static string Format(const string &msg, std::vector<ExceptionFormatValue> &values);
};

template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(PhysicalType value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(SQLString value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(SQLIdentifier value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(LogicalType value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(float value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(double value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(string value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(const char *value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(char *value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(hugeint_t value);
template <>
SPARCDB_API ExceptionFormatValue ExceptionFormatValue::CreateFormatValue(uhugeint_t value);

} // namespace sparcdb
