#include "sparcdb/parallel/task_notifier.hpp"
#include "sparcdb/main/client_context.hpp"
#include "sparcdb/main/client_context_state.hpp"

namespace sparcdb {

TaskNotifier::TaskNotifier(optional_ptr<ClientContext> context_p) : context(context_p) {
	if (context) {
		for (auto &state : context->registered_state->States()) {
			state->OnTaskStart(*context);
		}
	}
}

TaskNotifier::~TaskNotifier() {
	if (context) {
		for (auto &state : context->registered_state->States()) {
			state->OnTaskStop(*context);
		}
	}
}

} // namespace sparcdb
