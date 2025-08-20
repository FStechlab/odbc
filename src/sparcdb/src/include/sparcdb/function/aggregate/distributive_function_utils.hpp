//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/aggregate/distributive_function_utils.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/function_set.hpp"

namespace sparcdb {

struct CountFunctionBase {
	static AggregateFunction GetFunction();
};

struct FirstFunctionGetter {
	static AggregateFunction GetFunction(const LogicalType &type);
};

struct LastFunctionGetter {
	static AggregateFunction GetFunction(const LogicalType &type);
};

struct MinFunction {
	static AggregateFunction GetFunction();
};

struct MaxFunction {
	static AggregateFunction GetFunction();
};

} // namespace sparcdb
