#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/parallel/task_scheduler.hpp"

using sparcdb::DatabaseWrapper;

struct CAPITaskState {
	explicit CAPITaskState(sparcdb::DatabaseInstance &db)
	    : db(db), marker(sparcdb::make_uniq<sparcdb::atomic<bool>>(true)), execute_count(0) {
	}

	sparcdb::DatabaseInstance &db;
	sparcdb::unique_ptr<sparcdb::atomic<bool>> marker;
	sparcdb::atomic<idx_t> execute_count;
};

void sparcdb_execute_tasks(sparcdb_database database, idx_t max_tasks) {
	if (!database) {
		return;
	}
	auto wrapper = reinterpret_cast<DatabaseWrapper *>(database);
	auto &scheduler = sparcdb::TaskScheduler::GetScheduler(*wrapper->database->instance);
	scheduler.ExecuteTasks(max_tasks);
}

sparcdb_task_state sparcdb_create_task_state(sparcdb_database database) {
	if (!database) {
		return nullptr;
	}
	auto wrapper = reinterpret_cast<DatabaseWrapper *>(database);
	auto state = new CAPITaskState(*wrapper->database->instance);
	return state;
}

void sparcdb_execute_tasks_state(sparcdb_task_state state_p) {
	if (!state_p) {
		return;
	}
	auto state = (CAPITaskState *)state_p;
	auto &scheduler = sparcdb::TaskScheduler::GetScheduler(state->db);
	state->execute_count++;
	scheduler.ExecuteForever(state->marker.get());
}

idx_t sparcdb_execute_n_tasks_state(sparcdb_task_state state_p, idx_t max_tasks) {
	if (!state_p) {
		return 0;
	}
	auto state = (CAPITaskState *)state_p;
	auto &scheduler = sparcdb::TaskScheduler::GetScheduler(state->db);
	return scheduler.ExecuteTasks(state->marker.get(), max_tasks);
}

void sparcdb_finish_execution(sparcdb_task_state state_p) {
	if (!state_p) {
		return;
	}
	auto state = (CAPITaskState *)state_p;
	*state->marker = false;
	if (state->execute_count > 0) {
		// signal to the threads to wake up
		auto &scheduler = sparcdb::TaskScheduler::GetScheduler(state->db);
		scheduler.Signal(state->execute_count);
	}
}

bool sparcdb_task_state_is_finished(sparcdb_task_state state_p) {
	if (!state_p) {
		return false;
	}
	auto state = (CAPITaskState *)state_p;
	return !(*state->marker);
}

void sparcdb_destroy_task_state(sparcdb_task_state state_p) {
	if (!state_p) {
		return;
	}
	auto state = (CAPITaskState *)state_p;
	delete state;
}

bool sparcdb_execution_is_finished(sparcdb_connection con) {
	if (!con) {
		return false;
	}
	sparcdb::Connection *conn = (sparcdb::Connection *)con;
	return conn->context->ExecutionIsFinished();
}
