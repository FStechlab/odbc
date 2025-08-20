#include "sparcdb/transaction/rollback_state.hpp"
#include "sparcdb/transaction/append_info.hpp"
#include "sparcdb/transaction/delete_info.hpp"
#include "sparcdb/transaction/update_info.hpp"

#include "sparcdb/storage/table/chunk_info.hpp"

#include "sparcdb/catalog/catalog_entry.hpp"
#include "sparcdb/catalog/catalog_set.hpp"
#include "sparcdb/storage/data_table.hpp"
#include "sparcdb/storage/table/update_segment.hpp"
#include "sparcdb/storage/table/row_version_manager.hpp"

namespace sparcdb {

RollbackState::RollbackState(SparcTransaction &transaction_p) : transaction(transaction_p) {
}

void RollbackState::RollbackEntry(UndoFlags type, data_ptr_t data) {
	switch (type) {
	case UndoFlags::CATALOG_ENTRY: {
		// Load and undo the catalog entry.
		auto catalog_entry = Load<CatalogEntry *>(data);
		D_ASSERT(catalog_entry->set);
		catalog_entry->set->Undo(*catalog_entry);
		break;
	}
	case UndoFlags::INSERT_TUPLE: {
		auto info = reinterpret_cast<AppendInfo *>(data);
		// revert the append in the base table
		info->table->RevertAppend(transaction, info->start_row, info->count);
		break;
	}
	case UndoFlags::DELETE_TUPLE: {
		auto info = reinterpret_cast<DeleteInfo *>(data);
		// reset the deleted flag on rollback
		info->version_info->CommitDelete(info->vector_idx, NOT_DELETED_ID, *info);
		break;
	}
	case UndoFlags::UPDATE_TUPLE: {
		auto info = reinterpret_cast<UpdateInfo *>(data);
		info->segment->RollbackUpdate(*info);
		break;
	}
	case UndoFlags::SEQUENCE_VALUE:
		break;
	default: // LCOV_EXCL_START
		D_ASSERT(type == UndoFlags::EMPTY_ENTRY);
		break;
	} // LCOV_EXCL_STOP
}

} // namespace sparcdb
