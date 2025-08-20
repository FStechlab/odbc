//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/enums/profiler_format.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"

namespace sparcdb {

enum class ProfilerPrintFormat : uint8_t { QUERY_TREE, JSON, QUERY_TREE_OPTIMIZER, NO_OUTPUT, HTML, GRAPHVIZ };

} // namespace sparcdb
