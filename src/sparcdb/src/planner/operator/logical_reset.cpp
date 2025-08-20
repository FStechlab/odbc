#include "sparcdb/planner/operator/logical_reset.hpp"

namespace sparcdb {

idx_t LogicalReset::EstimateCardinality(ClientContext &context) {
	return 1;
}

} // namespace sparcdb
