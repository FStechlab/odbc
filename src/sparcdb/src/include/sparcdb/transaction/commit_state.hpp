//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/transaction/commit_state.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/transaction/undo_buffer.hpp"
#include "sparcdb/common/vector_size.hpp"

namespace sparcdb {
class CatalogEntry;
class DataChunk;
class SparcTransaction;
class WriteAheadLog;
class ClientContext;

struct DataTableInfo;
struct DeleteInfo;
struct UpdateInfo;

class CommitState {
public:
	explicit CommitState(SparcTransaction &transaction, transaction_t commit_id);

public:
	void CommitEntry(UndoFlags type, data_ptr_t data);
	void RevertCommit(UndoFlags type, data_ptr_t data);

private:
	void CommitEntryDrop(CatalogEntry &entry, data_ptr_t extra_data);

private:
	SparcTransaction &transaction;
	transaction_t commit_id;
};

} // namespace sparcdb
