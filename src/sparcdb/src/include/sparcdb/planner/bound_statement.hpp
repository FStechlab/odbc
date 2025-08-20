//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/planner/bound_statement.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/string.hpp"
#include "sparcdb/common/vector.hpp"

namespace sparcdb {

class LogicalOperator;
struct LogicalType;

struct BoundStatement {
	unique_ptr<LogicalOperator> plan;
	vector<LogicalType> types;
	vector<string> names;
};

} // namespace sparcdb
