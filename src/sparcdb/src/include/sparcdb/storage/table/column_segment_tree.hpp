//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/table/column_segment_tree.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/storage/table/segment_tree.hpp"
#include "sparcdb/storage/table/column_segment.hpp"

namespace sparcdb {

class ColumnSegmentTree : public SegmentTree<ColumnSegment> {};

} // namespace sparcdb
