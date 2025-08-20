#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/operator/logical_dummy_scan.hpp"
#include "sparcdb/planner/tableref/bound_dummytableref.hpp"

namespace sparcdb {

unique_ptr<LogicalOperator> Binder::CreatePlan(BoundEmptyTableRef &ref) {
	return make_uniq<LogicalDummyScan>(ref.bind_index);
}

} // namespace sparcdb
