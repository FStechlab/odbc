#include "sparcdb/execution/operator/scan/physical_dummy_scan.hpp"
#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_prepare.hpp"
#include "sparcdb/execution/operator/helper/physical_prepare.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalPrepare &op) {
	// Generate the physical plan only if all parameters are bound.
	// Otherwise, the physical plan is never used.
	D_ASSERT(op.children.size() <= 1);
	if (op.prepared->properties.bound_all_parameters && !op.children.empty()) {
		PhysicalPlanGenerator inner_planner(context);
		op.prepared->physical_plan = inner_planner.PlanInternal(*op.children[0]);
		op.prepared->types = op.prepared->physical_plan->Root().types;
	}
	return Make<PhysicalPrepare>(op.name, std::move(op.prepared), op.estimated_cardinality);
}

} // namespace sparcdb
