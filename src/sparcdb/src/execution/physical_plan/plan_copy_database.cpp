#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_copy_database.hpp"
#include "sparcdb/execution/operator/persistent/physical_copy_database.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalCopyDatabase &op) {
	return Make<PhysicalCopyDatabase>(op.types, op.estimated_cardinality, std::move(op.info));
}

} // namespace sparcdb
