#include "sparcdb/planner/operator/logical_set.hpp"

namespace sparcdb {

idx_t LogicalSet::EstimateCardinality(ClientContext &context) {
	return 1;
}

} // namespace sparcdb
