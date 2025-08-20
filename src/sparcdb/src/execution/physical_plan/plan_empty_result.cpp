#include "sparcdb/execution/operator/scan/physical_empty_result.hpp"
#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_empty_result.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalEmptyResult &op) {
	D_ASSERT(op.children.size() == 0);
	return Make<PhysicalEmptyResult>(op.types, op.estimated_cardinality);
}

} // namespace sparcdb
