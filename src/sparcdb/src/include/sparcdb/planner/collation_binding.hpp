//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/planner/collation_binding.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/function/cast/default_casts.hpp"
#include "sparcdb/common/enums/collation_type.hpp"

namespace sparcdb {
struct MapCastInfo;
struct MapCastNode;
struct DBConfig;

typedef bool (*try_push_collation_t)(ClientContext &context, unique_ptr<Expression> &source,
                                     const LogicalType &sql_type, CollationType type);

struct CollationCallback {
	explicit CollationCallback(try_push_collation_t try_push_collation_p) : try_push_collation(try_push_collation_p) {
	}

	try_push_collation_t try_push_collation;
};

class CollationBinding {
public:
	CollationBinding();

public:
	SPARCDB_API static CollationBinding &Get(ClientContext &context);
	SPARCDB_API static CollationBinding &Get(DatabaseInstance &db);

	SPARCDB_API void RegisterCollation(CollationCallback callback);
	SPARCDB_API bool PushCollation(ClientContext &context, unique_ptr<Expression> &source, const LogicalType &sql_type,
	                              CollationType type) const;

private:
	vector<CollationCallback> collations;
};

} // namespace sparcdb
