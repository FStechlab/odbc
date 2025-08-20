#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/operator/logical_pragma.hpp"

#include "sparcdb/execution/operator/helper/physical_pragma.hpp"
namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalPragma &op) {
	return Make<PhysicalPragma>(std::move(op.info), op.estimated_cardinality);
}

} // namespace sparcdb
