//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/common/types/sel_cache.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/types/vector_buffer.hpp"
#include "sparcdb/common/unordered_map.hpp"

namespace sparcdb {

//! Selection vector cache used for caching vector slices
struct SelCache {
	unordered_map<sel_t *, buffer_ptr<VectorBuffer>> cache;
};

} // namespace sparcdb
