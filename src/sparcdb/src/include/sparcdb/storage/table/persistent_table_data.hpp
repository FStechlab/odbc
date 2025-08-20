//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/table/persistent_table_data.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"
#include "sparcdb/common/vector.hpp"
#include "sparcdb/storage/data_pointer.hpp"
#include "sparcdb/storage/table/table_statistics.hpp"
#include "sparcdb/storage/metadata/metadata_manager.hpp"

namespace sparcdb {
class BaseStatistics;

class PersistentTableData {
public:
	explicit PersistentTableData(idx_t column_count);
	~PersistentTableData();

	TableStatistics table_stats;
	idx_t total_rows;
	idx_t row_group_count;
	MetaBlockPointer block_pointer;
};

} // namespace sparcdb
