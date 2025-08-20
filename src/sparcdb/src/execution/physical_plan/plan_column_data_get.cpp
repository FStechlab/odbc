#include "sparcdb/execution/operator/scan/physical_column_data_scan.hpp"
#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_column_data_get.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalColumnDataGet &op) {
	D_ASSERT(op.children.empty());
	D_ASSERT(op.collection);
	return Make<PhysicalColumnDataScan>(op.types, PhysicalOperatorType::COLUMN_DATA_SCAN, op.estimated_cardinality,
	                                    std::move(op.collection));
}

} // namespace sparcdb
