//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/enums/prepared_statement_mode.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"

namespace sparcdb {

enum class PreparedStatementMode : uint8_t {
	PREPARE_ONLY,
	PREPARE_AND_EXECUTE,
};

} // namespace sparcdb
