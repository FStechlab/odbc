//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/main/valid_checker.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/constants.hpp"
#include "sparcdb/common/atomic.hpp"
#include "sparcdb/common/mutex.hpp"

namespace sparcdb {
class DatabaseInstance;
class MetaTransaction;

class ValidChecker {
public:
	ValidChecker();

	SPARCDB_API static ValidChecker &Get(DatabaseInstance &db);
	SPARCDB_API static ValidChecker &Get(MetaTransaction &transaction);

	SPARCDB_API void Invalidate(string error);
	SPARCDB_API bool IsInvalidated();
	SPARCDB_API string InvalidatedMessage();

	template <class T>
	static bool IsInvalidated(T &o) {
		return Get(o).IsInvalidated();
	}
	template <class T>
	static void Invalidate(T &o, string error) {
		Get(o).Invalidate(std::move(error));
	}

	template <class T>
	static string InvalidatedMessage(T &o) {
		return Get(o).InvalidatedMessage();
	}

private:
	//! Set to true if a fatal exception has occurred
	mutex invalidate_lock;
	atomic<bool> is_invalidated;
	string invalidated_msg;
};

} // namespace sparcdb
