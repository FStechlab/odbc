#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/operator/logical_cteref.hpp"
#include "sparcdb/planner/tableref/bound_cteref.hpp"

namespace sparcdb {

unique_ptr<LogicalOperator> Binder::CreatePlan(BoundCTERef &ref) {
	return make_uniq<LogicalCTERef>(ref.bind_index, ref.cte_index, ref.types, ref.bound_columns, ref.materialized_cte,
	                                ref.is_recurring);
}

} // namespace sparcdb
