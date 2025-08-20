//===----------------------------------------------------------------------===//
//                         SparcDB
//
// extension/core_functions/include/core_functions/function_list.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/function_list.hpp"

namespace sparcdb {

struct CoreFunctionList {
	static const StaticFunctionDefinition *GetFunctionList();
};

} // namespace sparcdb
