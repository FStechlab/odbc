//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/enums/explain_format.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/typedefs.hpp"

namespace sparcdb {

enum class ExplainFormat : uint8_t { DEFAULT, TEXT, JSON, HTML, GRAPHVIZ };

} // namespace sparcdb
