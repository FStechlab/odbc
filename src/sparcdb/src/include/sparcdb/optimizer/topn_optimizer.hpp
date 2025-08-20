//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/optimizer/topn_optimizer.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"

namespace sparcdb {
class LogicalOperator;
class LogicalTopN;
class Optimizer;

class TopN {
public:
	//! Optimize ORDER BY + LIMIT to TopN
	unique_ptr<LogicalOperator> Optimize(unique_ptr<LogicalOperator> op);
	//! Whether we can perform the optimization on this operator
	static bool CanOptimize(LogicalOperator &op);

private:
	void PushdownDynamicFilters(LogicalTopN &op);
};

} // namespace sparcdb
