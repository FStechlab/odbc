//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/optimizer/sampling_pushdown.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"
#include "sparcdb/planner/logical_operator.hpp"
#include "sparcdb/common/unique_ptr.hpp"

namespace sparcdb {
class LocigalOperator;
class Optimizer;

class SamplingPushdown {
public:
	//! Optimize SYSTEM SAMPLING + SCAN to SAMPLE SCAN
	unique_ptr<LogicalOperator> Optimize(unique_ptr<LogicalOperator> op);
};

} // namespace sparcdb
