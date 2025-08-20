//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/named_parameter_map.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/case_insensitive_map.hpp"
#include "sparcdb/common/types.hpp"
namespace sparcdb {

using named_parameter_type_map_t = case_insensitive_map_t<LogicalType>;
using named_parameter_map_t = case_insensitive_map_t<Value>;

} // namespace sparcdb
