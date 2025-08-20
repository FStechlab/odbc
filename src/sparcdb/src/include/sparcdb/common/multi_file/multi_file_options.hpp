//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/multi_file/multi_file_options.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/case_insensitive_map.hpp"
#include "sparcdb/common/hive_partitioning.hpp"
#include "sparcdb/common/types.hpp"
#include "sparcdb/main/client_context.hpp"

namespace sparcdb {
struct BindInfo;
class MultiFileList;

enum class MultiFileColumnMappingMode : uint8_t { BY_NAME, BY_FIELD_ID };

struct MultiFileOptions {
	bool filename = false;
	bool hive_partitioning = false;
	bool auto_detect_hive_partitioning = true;
	bool union_by_name = false;
	bool hive_types_autocast = true;
	MultiFileColumnMappingMode mapping = MultiFileColumnMappingMode::BY_NAME;

	case_insensitive_map_t<LogicalType> hive_types_schema;

	// Default/configurable name of the column containing the file names
	static constexpr const char *DEFAULT_FILENAME_COLUMN = "filename";
	string filename_column = DEFAULT_FILENAME_COLUMN;
	// These are used to pass options through custom multifilereaders
	case_insensitive_map_t<Value> custom_options;

	SPARCDB_API void Serialize(Serializer &serializer) const;
	SPARCDB_API static MultiFileOptions Deserialize(Deserializer &source);
	SPARCDB_API void AddBatchInfo(BindInfo &bind_info) const;
	SPARCDB_API void AutoDetectHivePartitioning(MultiFileList &files, ClientContext &context);
	SPARCDB_API static bool AutoDetectHivePartitioningInternal(MultiFileList &files, ClientContext &context);
	SPARCDB_API void AutoDetectHiveTypesInternal(MultiFileList &files, ClientContext &context);
	SPARCDB_API void VerifyHiveTypesArePartitions(const std::map<string, string> &partitions) const;
	SPARCDB_API LogicalType GetHiveLogicalType(const string &hive_partition_column) const;
	SPARCDB_API Value GetHivePartitionValue(const string &base, const string &entry, ClientContext &context) const;
	SPARCDB_API bool AnySet() const;
};

} // namespace sparcdb
