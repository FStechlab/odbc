//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/enums/on_entry_not_found.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"

namespace sparcdb {

enum class OnEntryNotFound : uint8_t { THROW_EXCEPTION = 0, RETURN_NULL = 1 };

} // namespace sparcdb
