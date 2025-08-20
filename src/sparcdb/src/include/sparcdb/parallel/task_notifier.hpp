//===----------------------------------------------------------------------===//
//                         SparcDB
//
// sparcdb/parallel/task_notifier.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "sparcdb/common/optional_ptr.hpp"

namespace sparcdb {
class ClientContext;

//! The TaskNotifier notifies ClientContextState listener about started / stopped tasks
class TaskNotifier {
public:
	explicit TaskNotifier(optional_ptr<ClientContext> context_p);

	~TaskNotifier();

private:
	optional_ptr<ClientContext> context;
};

} // namespace sparcdb
