#include "sparcdb/execution/operator/schema/physical_create_table.hpp"

#include "sparcdb/catalog/catalog.hpp"
#include "sparcdb/catalog/catalog_entry/table_catalog_entry.hpp"
#include "sparcdb/execution/expression_executor.hpp"
#include "sparcdb/storage/data_table.hpp"

namespace sparcdb {

PhysicalCreateTable::PhysicalCreateTable(LogicalOperator &op, SchemaCatalogEntry &schema,
                                         unique_ptr<BoundCreateTableInfo> info, idx_t estimated_cardinality)
    : PhysicalOperator(PhysicalOperatorType::CREATE_TABLE, op.types, estimated_cardinality), schema(schema),
      info(std::move(info)) {
}

//===--------------------------------------------------------------------===//
// Source
//===--------------------------------------------------------------------===//
SourceResultType PhysicalCreateTable::GetData(ExecutionContext &context, DataChunk &chunk,
                                              OperatorSourceInput &input) const {
	auto &catalog = schema.catalog;
	catalog.CreateTable(catalog.GetCatalogTransaction(context.client), schema, *info);

	return SourceResultType::FINISHED;
}

} // namespace sparcdb
