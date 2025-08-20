#include "sparcdb/execution/operator/schema/physical_detach.hpp"
#include "sparcdb/parser/parsed_data/detach_info.hpp"
#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/main/database_manager.hpp"
#include "sparcdb/main/attached_database.hpp"
#include "sparcdb/main/database.hpp"
#include "sparcdb/storage/storage_extension.hpp"

namespace sparcdb {

//===--------------------------------------------------------------------===//
// Source
//===--------------------------------------------------------------------===//
SourceResultType PhysicalDetach::GetData(ExecutionContext &context, DataChunk &chunk,
                                         OperatorSourceInput &input) const {
	auto &db_manager = DatabaseManager::Get(context.client);
	db_manager.DetachDatabase(context.client, info->name, info->if_not_found);

	return SourceResultType::FINISHED;
}

} // namespace sparcdb
