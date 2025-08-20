//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/error_data.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/string.hpp"

namespace sparcdb {
class ParsedExpression;
class TableRef;

class ErrorData {
public:
	//! Not initialized, default constructor
	SPARCDB_API ErrorData();
	//! From std::exception
	SPARCDB_API ErrorData(const std::exception &ex); // NOLINT: allow implicit construction from exception
	//! From a raw string and exception type
	SPARCDB_API explicit ErrorData(ExceptionType type, const string &raw_message);
	//! From a raw string
	SPARCDB_API explicit ErrorData(const string &raw_message);

public:
	//! Throw the error
	[[noreturn]] SPARCDB_API void Throw(const string &prepended_message = "") const;
	//! Get the internal exception type of the error
	SPARCDB_API const ExceptionType &Type() const;
	//! Used in clients like C-API, creates the final message and returns a reference to it
	SPARCDB_API const string &Message() const {
		return final_message;
	}
	SPARCDB_API const string &RawMessage() const {
		return raw_message;
	}
	SPARCDB_API bool operator==(const ErrorData &other) const;

	inline bool HasError() const {
		return initialized;
	}
	const unordered_map<string, string> &ExtraInfo() const {
		return extra_info;
	}

	SPARCDB_API void FinalizeError();
	SPARCDB_API void AddErrorLocation(const string &query);
	SPARCDB_API void ConvertErrorToJSON();

	SPARCDB_API void AddQueryLocation(optional_idx query_location);
	SPARCDB_API void AddQueryLocation(QueryErrorContext error_context);
	SPARCDB_API void AddQueryLocation(const ParsedExpression &ref);
	SPARCDB_API void AddQueryLocation(const TableRef &ref);

private:
	//! Whether this ErrorData contains an exception or not
	bool initialized;
	//! The ExceptionType of the preserved exception
	ExceptionType type;
	//! The message the exception was constructed with (does not contain the Exception Type)
	string raw_message;
	//! The final message (stored in the preserved error for compatibility reasons with C-API)
	string final_message;
	//! Extra exception info
	unordered_map<string, string> extra_info;

private:
	SPARCDB_API static string SanitizeErrorMessage(string error);
	SPARCDB_API string ConstructFinalMessage() const;
};

} // namespace sparcdb
