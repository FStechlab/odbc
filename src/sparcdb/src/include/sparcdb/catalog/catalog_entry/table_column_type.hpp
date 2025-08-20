//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/catalog/catalog_entry/table_column_type.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"

namespace sparcdb {

enum class TableColumnType : uint8_t { STANDARD = 0, GENERATED = 1 };

} // namespace sparcdb
