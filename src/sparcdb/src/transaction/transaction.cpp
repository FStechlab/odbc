#include "sparcdb/transaction/transaction.hpp"
#include "sparcdb/transaction/meta_transaction.hpp"
#include "sparcdb/transaction/transaction_manager.hpp"
#include "sparcdb/main/client_context.hpp"

namespace sparcdb {

Transaction::Transaction(TransactionManager &manager_p, ClientContext &context_p)
    : manager(manager_p), context(context_p.shared_from_this()), active_query(MAXIMUM_QUERY_ID), is_read_only(true) {
}

Transaction::~Transaction() {
}

bool Transaction::IsReadOnly() {
	return is_read_only;
}

void Transaction::SetReadWrite() {
	D_ASSERT(is_read_only);
	is_read_only = false;
}

} // namespace sparcdb
