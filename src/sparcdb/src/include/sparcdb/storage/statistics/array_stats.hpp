//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/statistics/array_stats.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/exception.hpp"

namespace sparcdb {
class BaseStatistics;
struct SelectionVector;
class Vector;
class Serializer;
class Deserializer;

struct ArrayStats {
	SPARCDB_API static void Construct(BaseStatistics &stats);
	SPARCDB_API static BaseStatistics CreateUnknown(LogicalType type);
	SPARCDB_API static BaseStatistics CreateEmpty(LogicalType type);

	SPARCDB_API static const BaseStatistics &GetChildStats(const BaseStatistics &stats);
	SPARCDB_API static BaseStatistics &GetChildStats(BaseStatistics &stats);
	SPARCDB_API static void SetChildStats(BaseStatistics &stats, unique_ptr<BaseStatistics> new_stats);

	SPARCDB_API static void Serialize(const BaseStatistics &stats, Serializer &serializer);
	SPARCDB_API static void Deserialize(Deserializer &deserializer, BaseStatistics &base);

	SPARCDB_API static string ToString(const BaseStatistics &stats);

	SPARCDB_API static void Merge(BaseStatistics &stats, const BaseStatistics &other);
	SPARCDB_API static void Copy(BaseStatistics &stats, const BaseStatistics &other);
	SPARCDB_API static void Verify(const BaseStatistics &stats, Vector &vector, const SelectionVector &sel, idx_t count);
};

} // namespace sparcdb
