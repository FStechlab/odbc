//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/function/table/summary.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/table_function.hpp"
#include "sparcdb/function/built_in_functions.hpp"

namespace sparcdb {

struct SummaryTableFunction {
	static void RegisterFunction(BuiltinFunctions &set);
};

} // namespace sparcdb
