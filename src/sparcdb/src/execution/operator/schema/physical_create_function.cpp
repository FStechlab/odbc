#include "sparcdb/execution/operator/schema/physical_create_function.hpp"

#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/catalog/catalog_entry/scalar_macro_catalog_entry.hpp"

namespace sparcdb {

//===--------------------------------------------------------------------===//
// Source
//===--------------------------------------------------------------------===//
SourceResultType PhysicalCreateFunction::GetData(ExecutionContext &context, DataChunk &chunk,
                                                 OperatorSourceInput &input) const {
	auto &catalog = Catalog::GetCatalog(context.client, info->catalog);
	catalog.CreateFunction(context.client, *info);

	return SourceResultType::FINISHED;
}

} // namespace sparcdb
