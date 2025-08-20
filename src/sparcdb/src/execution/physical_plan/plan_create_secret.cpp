#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_create_secret.hpp"
#include "sparcdb/execution/operator/helper/physical_create_secret.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalCreateSecret &op) {
	return Make<PhysicalCreateSecret>(op.secret_input, op.estimated_cardinality);
}

} // namespace sparcdb
