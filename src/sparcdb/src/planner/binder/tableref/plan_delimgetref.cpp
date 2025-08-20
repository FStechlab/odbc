#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/operator/logical_get.hpp"
#include "sparcdb/planner/tableref/bound_basetableref.hpp"
#include "sparcdb/planner/operator/logical_delim_get.hpp"
namespace sparcdb {

unique_ptr<LogicalOperator> Binder::CreatePlan(BoundDelimGetRef &ref) {
	return make_uniq<LogicalDelimGet>(ref.bind_index, ref.column_types);
}

} // namespace sparcdb
