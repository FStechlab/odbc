//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/statistics/segment_statistics.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/storage/statistics/base_statistics.hpp"

namespace sparcdb {

class SegmentStatistics {
public:
	explicit SegmentStatistics(LogicalType type);
	explicit SegmentStatistics(BaseStatistics statistics);

	//! Type-specific statistics of the segment
	BaseStatistics statistics;
};

} // namespace sparcdb
