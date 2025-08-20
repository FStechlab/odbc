#include "sparcdb/planner/binder.hpp"
#include "sparcdb/parser/tableref/column_data_ref.hpp"
#include "sparcdb/planner/tableref/bound_column_data_ref.hpp"
#include "sparcdb/planner/operator/logical_column_data_get.hpp"

namespace sparcdb {

unique_ptr<BoundTableRef> Binder::Bind(ColumnDataRef &ref) {
	auto &collection = *ref.collection;
	auto types = collection.Types();
	auto result = make_uniq<BoundColumnDataRef>(collection);
	result->bind_index = GenerateTableIndex();
	bind_context.AddGenericBinding(result->bind_index, ref.alias, ref.expected_names, types);
	return unique_ptr_cast<BoundColumnDataRef, BoundTableRef>(std::move(result));
}

} // namespace sparcdb
