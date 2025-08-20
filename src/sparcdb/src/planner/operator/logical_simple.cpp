#include "sparcdb/planner/operator/logical_simple.hpp"
#include "sparcdb/parser/parsed_data/alter_info.hpp"
#include "sparcdb/parser/parsed_data/attach_info.hpp"
#include "sparcdb/parser/parsed_data/drop_info.hpp"
#include "sparcdb/parser/parsed_data/load_info.hpp"
#include "sparcdb/parser/parsed_data/transaction_info.hpp"
#include "sparcdb/parser/parsed_data/vacuum_info.hpp"
#include "sparcdb/parser/parsed_data/detach_info.hpp"

namespace sparcdb {

idx_t LogicalSimple::EstimateCardinality(ClientContext &context) {
	return 1;
}

} // namespace sparcdb
