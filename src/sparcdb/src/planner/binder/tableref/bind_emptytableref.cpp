#include "sparcdb/parser/tableref/emptytableref.hpp"
#include "sparcdb/planner/binder.hpp"
#include "sparcdb/planner/tableref/bound_dummytableref.hpp"

namespace sparcdb {

unique_ptr<BoundTableRef> Binder::Bind(EmptyTableRef &ref) {
	return make_uniq<BoundEmptyTableRef>(GenerateTableIndex());
}

} // namespace sparcdb
