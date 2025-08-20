//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/transaction/transaction_data.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/optional_ptr.hpp"

namespace sparcdb {
class SparcTransaction;
class Transaction;

struct TransactionData {
	TransactionData(SparcTransaction &transaction_p); // NOLINT: allow implicit conversion
	TransactionData(transaction_t transaction_id_p, transaction_t start_time_p);

	optional_ptr<SparcTransaction> transaction;
	transaction_t transaction_id;
	transaction_t start_time;
};

} // namespace sparcdb
