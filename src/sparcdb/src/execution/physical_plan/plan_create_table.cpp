#include "sparcdb/catalog/catalog_entry/scalar_function_catalog_entry.hpp"
#include "sparcdb/catalog/catalog_entry/schema_catalog_entry.hpp"
#include "sparcdb/catalog/catalog_entry/table_catalog_entry.hpp"
#include "sparcdb/catalog/sparc_catalog.hpp"
#include "sparcdb/execution/operator/persistent/physical_batch_insert.hpp"
#include "sparcdb/execution/operator/persistent/physical_insert.hpp"
#include "sparcdb/execution/operator/schema/physical_create_table.hpp"
#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/main/config.hpp"
#include "sparcdb/parallel/task_scheduler.hpp"
#include "sparcdb/parser/parsed_data/create_table_info.hpp"
#include "sparcdb/planner/constraints/bound_check_constraint.hpp"
#include "sparcdb/planner/expression/bound_function_expression.hpp"
#include "sparcdb/planner/operator/logical_create_table.hpp"

namespace sparcdb {

PhysicalOperator &SparcCatalog::PlanCreateTableAs(ClientContext &context, PhysicalPlanGenerator &planner,
                                                 LogicalCreateTable &op, PhysicalOperator &plan) {
	bool parallel_streaming_insert = !PhysicalPlanGenerator::PreserveInsertionOrder(context, plan);
	bool use_batch_index = PhysicalPlanGenerator::UseBatchIndex(context, plan);
	auto num_threads = TaskScheduler::GetScheduler(context).NumberOfThreads();
	if (!parallel_streaming_insert && use_batch_index) {
		auto &insert = planner.Make<PhysicalBatchInsert>(op, op.schema, std::move(op.info), 0U);
		D_ASSERT(op.children.size() == 1);
		insert.children.push_back(plan);
		return insert;
	}

	auto parallel = parallel_streaming_insert && num_threads > 1;
	auto &insert = planner.Make<PhysicalInsert>(op, op.schema, std::move(op.info), 0U, parallel);
	D_ASSERT(op.children.size() == 1);
	insert.children.push_back(plan);
	return insert;
}

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalCreateTable &op) {
	const auto &create_info = op.info->base->Cast<CreateTableInfo>();
	auto &catalog = op.info->schema.catalog;
	auto existing_entry = catalog.GetEntry(context, CatalogType::TABLE_ENTRY, create_info.schema, create_info.table,
	                                       OnEntryNotFound::RETURN_NULL);
	bool replace = op.info->Base().on_conflict == OnCreateConflict::REPLACE_ON_CONFLICT;
	if ((!existing_entry || replace) && !op.children.empty()) {
		auto &plan = CreatePlan(*op.children[0]);
		return op.schema.catalog.PlanCreateTableAs(context, *this, op, plan);
	}
	return Make<PhysicalCreateTable>(op, op.schema, std::move(op.info), op.estimated_cardinality);
}

} // namespace sparcdb
