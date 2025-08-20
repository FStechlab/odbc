#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_reset.hpp"
#include "sparcdb/execution/operator/helper/physical_reset.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalReset &op) {
	return Make<PhysicalReset>(op.name, op.scope, op.estimated_cardinality);
}

} // namespace sparcdb
