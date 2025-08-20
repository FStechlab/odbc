//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/scalar/operators.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/function_set.hpp"
#include "sparcdb/function/scalar_function.hpp"
#include "sparcdb/function/built_in_functions.hpp"

namespace sparcdb {

struct AddFunction {
	static ScalarFunction GetFunction(const LogicalType &type);
	static ScalarFunction GetFunction(const LogicalType &left_type, const LogicalType &right_type);
};

struct SubtractFunction {
	static ScalarFunction GetFunction(const LogicalType &type);
	static ScalarFunction GetFunction(const LogicalType &left_type, const LogicalType &right_type);
};

} // namespace sparcdb
