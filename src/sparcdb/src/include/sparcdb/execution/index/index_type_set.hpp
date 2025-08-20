//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/execution/index/index_type_set.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/execution/index/index_type.hpp"
#include "sparcdb/common/mutex.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"
#include "sparcdb/common/string.hpp"
#include "sparcdb/common/optional_ptr.hpp"

namespace sparcdb {

class IndexTypeSet {
	mutex lock;
	case_insensitive_map_t<IndexType> functions;

public:
	IndexTypeSet();
	SPARCDB_API optional_ptr<IndexType> FindByName(const string &name);
	SPARCDB_API void RegisterIndexType(const IndexType &index_type);
};

} // namespace sparcdb
