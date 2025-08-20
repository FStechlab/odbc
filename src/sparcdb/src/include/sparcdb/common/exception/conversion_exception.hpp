//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/exception/conversion_exception.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/optional_idx.hpp"

namespace sparcdb {

class ConversionException : public Exception {
public:
	SPARCDB_API explicit ConversionException(const string &msg);
	SPARCDB_API explicit ConversionException(optional_idx error_location, const string &msg);
	SPARCDB_API ConversionException(const PhysicalType orig_type, const PhysicalType new_type);
	SPARCDB_API ConversionException(const LogicalType &orig_type, const LogicalType &new_type);

	template <typename... ARGS>
	explicit ConversionException(const string &msg, ARGS... params)
	    : ConversionException(ConstructMessage(msg, params...)) {
	}
	template <typename... ARGS>
	explicit ConversionException(optional_idx error_location, const string &msg, ARGS... params)
	    : ConversionException(error_location, ConstructMessage(msg, params...)) {
	}
};

} // namespace sparcdb
