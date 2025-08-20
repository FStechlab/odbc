//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/adbc/wrappers.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb.h"
#include "sparcdb/common/string.hpp"
#include "sparcdb/common/unordered_map.hpp"

namespace sparcdb {

struct SparcDBAdbcConnectionWrapper {
	sparcdb_connection connection;
	unordered_map<string, string> options;
};
} // namespace sparcdb
