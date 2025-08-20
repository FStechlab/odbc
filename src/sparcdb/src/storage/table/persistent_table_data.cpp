#include "sparcdb/storage/table/persistent_table_data.hpp"
#include "sparcdb/storage/statistics/base_statistics.hpp"

namespace sparcdb {

PersistentTableData::PersistentTableData(idx_t column_count) : total_rows(0), row_group_count(0) {
}

PersistentTableData::~PersistentTableData() {
}

} // namespace sparcdb
