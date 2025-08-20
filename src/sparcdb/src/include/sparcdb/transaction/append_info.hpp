//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/transaction/append_info.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"

namespace sparcdb {
class DataTable;

struct AppendInfo {
	DataTable *table;
	idx_t start_row;
	idx_t count;
};

} // namespace sparcdb
