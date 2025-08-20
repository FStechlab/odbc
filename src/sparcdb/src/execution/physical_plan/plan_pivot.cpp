#include "sparcdb/execution/operator/projection/physical_pivot.hpp"
#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_pivot.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalPivot &op) {
	D_ASSERT(op.children.size() == 1);
	auto &plan = CreatePlan(*op.children[0]);
	return Make<PhysicalPivot>(std::move(op.types), plan, std::move(op.bound_pivot));
}

} // namespace sparcdb
