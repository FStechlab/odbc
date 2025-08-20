#pragma once

#include "sparcdb/common/common.hpp"
#include "sparcdb/common/types/selection_vector.hpp"
#include "sparcdb/common/types/vector.hpp"
#include "sparcdb/common/unordered_set.hpp"

namespace sparcdb {

class Index;

class ConflictInfo {
public:
	explicit ConflictInfo(const unordered_set<column_t> &column_ids, bool only_check_unique = true)
	    : column_ids(column_ids), only_check_unique(only_check_unique) {
	}
	const unordered_set<column_t> &column_ids;

public:
	bool ConflictTargetMatches(Index &index) const;

public:
	bool only_check_unique = true;
};

} // namespace sparcdb
