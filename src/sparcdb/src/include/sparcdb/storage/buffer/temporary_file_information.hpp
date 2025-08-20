//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/storage/buffer/temporary_file_information.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/enums/memory_tag.hpp"

namespace sparcdb {

struct MemoryInformation {
	MemoryTag tag;
	idx_t size;
	idx_t evicted_data;
};

struct TemporaryFileInformation {
	string path;
	idx_t size;
};

struct CachedFileInformation {
	string path;
	idx_t nr_bytes;
	idx_t location;
	bool loaded;
};

} // namespace sparcdb
