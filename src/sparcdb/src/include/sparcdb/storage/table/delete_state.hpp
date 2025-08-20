//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/table/delete_state.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/storage/table/append_state.hpp"

namespace sparcdb {
class TableCatalogEntry;

struct TableDeleteState {
	unique_ptr<ConstraintState> constraint_state;
	bool has_delete_constraints = false;
	DataChunk verify_chunk;
	vector<StorageIndex> col_ids;
};

} // namespace sparcdb
