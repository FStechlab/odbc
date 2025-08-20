//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/exception/transaction_exception.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/exception.hpp"

namespace sparcdb {

class TransactionException : public Exception {
public:
	SPARCDB_API explicit TransactionException(const string &msg);

	template <typename... ARGS>
	explicit TransactionException(const string &msg, ARGS... params)
	    : TransactionException(ConstructMessage(msg, params...)) {
	}
};

} // namespace sparcdb
