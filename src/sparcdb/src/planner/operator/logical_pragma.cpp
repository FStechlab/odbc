#include "sparcdb/planner/operator/logical_pragma.hpp"

namespace sparcdb {

idx_t LogicalPragma::EstimateCardinality(ClientContext &context) {
	return 1;
}

} // namespace sparcdb
