#include "sparcdb/execution/operator/schema/physical_alter.hpp"
#include "sparcdb/parser/parsed_data/alter_table_info.hpp"
#include "sparcdb/main/database_manager.hpp"
#include "sparcdb/catalog/catalog.hpp"

namespace sparcdb {

//===--------------------------------------------------------------------===//
// Source
//===--------------------------------------------------------------------===//
SourceResultType PhysicalAlter::GetData(ExecutionContext &context, DataChunk &chunk, OperatorSourceInput &input) const {
	auto &catalog = Catalog::GetCatalog(context.client, info->catalog);
	catalog.Alter(context.client, *info);
	return SourceResultType::FINISHED;
}

} // namespace sparcdb
