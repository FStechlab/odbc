//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/cgroups.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/optional_idx.hpp"
#include "sparcdb/common/file_system.hpp"

namespace sparcdb {

class CGroups {
public:
	static optional_idx GetMemoryLimit(FileSystem &fs);
	static idx_t GetCPULimit(FileSystem &fs, idx_t physical_cores);
};

} // namespace sparcdb
