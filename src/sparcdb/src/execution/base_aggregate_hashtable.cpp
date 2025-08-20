#include "sparcdb/execution/base_aggregate_hashtable.hpp"
#include "sparcdb/planner/expression/bound_aggregate_expression.hpp"
#include "sparcdb/storage/buffer_manager.hpp"

namespace sparcdb {

BaseAggregateHashTable::BaseAggregateHashTable(ClientContext &context, Allocator &allocator,
                                               const vector<AggregateObject> &aggregates,
                                               vector<LogicalType> payload_types_p)
    : allocator(allocator), buffer_manager(BufferManager::GetBufferManager(context)),
      layout_ptr(make_shared_ptr<TupleDataLayout>()), payload_types(std::move(payload_types_p)) {
	filter_set.Initialize(context, aggregates, payload_types);
}

} // namespace sparcdb
