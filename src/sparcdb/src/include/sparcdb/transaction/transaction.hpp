//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/transaction/transaction.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/catalog/catalog_entry/sequence_catalog_entry.hpp"
#include "sparcdb/common/types/data_chunk.hpp"
#include "sparcdb/transaction/transaction_data.hpp"
#include "sparcdb/common/shared_ptr.hpp"
#include "sparcdb/common/atomic.hpp"

namespace sparcdb {
class SequenceCatalogEntry;
class SchemaCatalogEntry;

class AttachedDatabase;
class ColumnData;
class ClientContext;
class CatalogEntry;
class DataTable;
class DatabaseInstance;
class LocalStorage;
class MetaTransaction;
class TransactionManager;
class WriteAheadLog;

class ChunkVectorInfo;

struct DeleteInfo;
struct UpdateInfo;

//! The transaction object holds information about a currently running or past
//! transaction
class Transaction {
public:
	SPARCDB_API Transaction(TransactionManager &manager, ClientContext &context);
	SPARCDB_API virtual ~Transaction();

	TransactionManager &manager;
	weak_ptr<ClientContext> context;
	//! The current active query for the transaction. Set to MAXIMUM_QUERY_ID if
	//! no query is active.
	atomic<transaction_t> active_query;

public:
	SPARCDB_API static Transaction &Get(ClientContext &context, AttachedDatabase &db);
	SPARCDB_API static Transaction &Get(ClientContext &context, Catalog &catalog);
	//! Returns the transaction for the given context if it has already been started
	SPARCDB_API static optional_ptr<Transaction> TryGet(ClientContext &context, AttachedDatabase &db);

	//! Whether or not the transaction has made any modifications to the database so far
	SPARCDB_API bool IsReadOnly();
	//! Promotes the transaction to a read-write transaction
	SPARCDB_API virtual void SetReadWrite();

	virtual bool IsSparcTransaction() const {
		return false;
	}

public:
	template <class TARGET>
	TARGET &Cast() {
		DynamicCastCheck<TARGET>(this);
		return reinterpret_cast<TARGET &>(*this);
	}
	template <class TARGET>
	const TARGET &Cast() const {
		DynamicCastCheck<TARGET>(this);
		return reinterpret_cast<const TARGET &>(*this);
	}

private:
	bool is_read_only;
};

} // namespace sparcdb
