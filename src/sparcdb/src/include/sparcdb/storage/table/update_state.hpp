//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/table/update_state.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/storage/table/append_state.hpp"

namespace sparcdb {
class TableCatalogEntry;

struct TableUpdateState {
	unique_ptr<ConstraintState> constraint_state;
};

} // namespace sparcdb
