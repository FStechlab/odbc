#include "sparcdb/transaction/transaction_manager.hpp"

namespace sparcdb {

TransactionManager::TransactionManager(AttachedDatabase &db) : db(db) {
}

TransactionManager::~TransactionManager() {
}

} // namespace sparcdb
