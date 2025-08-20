#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/operator/logical_get.hpp"
#include "sparcdb/planner/tableref/bound_basetableref.hpp"

namespace sparcdb {

unique_ptr<LogicalOperator> Binder::CreatePlan(BoundBaseTableRef &ref) {
	return std::move(ref.get);
}

} // namespace sparcdb
