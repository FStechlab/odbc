#include "sparcdb/storage/statistics/segment_statistics.hpp"

#include "sparcdb/common/exception.hpp"

namespace sparcdb {

SegmentStatistics::SegmentStatistics(LogicalType type) : statistics(BaseStatistics::CreateEmpty(std::move(type))) {
}

SegmentStatistics::SegmentStatistics(BaseStatistics stats) : statistics(std::move(stats)) {
}

} // namespace sparcdb
