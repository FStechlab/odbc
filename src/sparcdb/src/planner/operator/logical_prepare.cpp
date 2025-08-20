#include "sparcdb/planner/operator/logical_prepare.hpp"

namespace sparcdb {

idx_t LogicalPrepare::EstimateCardinality(ClientContext &context) {
	return 1;
}

} // namespace sparcdb
