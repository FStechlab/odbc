#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/main/query_result.hpp"
#include "sparcdb/main/pending_query_result.hpp"
#include "sparcdb/common/error_data.hpp"
#include "sparcdb/common/case_insensitive_map.hpp"
#include "sparcdb/common/optional_ptr.hpp"

using sparcdb::case_insensitive_map_t;
using sparcdb::make_uniq;
using sparcdb::optional_ptr;
using sparcdb::PendingExecutionResult;
using sparcdb::PendingQueryResult;
using sparcdb::PendingStatementWrapper;
using sparcdb::PreparedStatementWrapper;
using sparcdb::Value;

sparcdb_state sparcdb_pending_prepared_internal(sparcdb_prepared_statement prepared_statement,
                                              sparcdb_pending_result *out_result, bool allow_streaming) {
	if (!prepared_statement || !out_result) {
		return SparcDBError;
	}
	auto wrapper = reinterpret_cast<PreparedStatementWrapper *>(prepared_statement);
	auto result = new PendingStatementWrapper();
	result->allow_streaming = allow_streaming;

	try {
		result->statement = wrapper->statement->PendingQuery(wrapper->values, allow_streaming);
	} catch (std::exception &ex) {
		result->statement = make_uniq<PendingQueryResult>(sparcdb::ErrorData(ex));
	}
	sparcdb_state return_value = !result->statement->HasError() ? SparcDBSuccess : SparcDBError;
	*out_result = reinterpret_cast<sparcdb_pending_result>(result);

	return return_value;
}

sparcdb_state sparcdb_pending_prepared(sparcdb_prepared_statement prepared_statement, sparcdb_pending_result *out_result) {
	return sparcdb_pending_prepared_internal(prepared_statement, out_result, false);
}

sparcdb_state sparcdb_pending_prepared_streaming(sparcdb_prepared_statement prepared_statement,
                                               sparcdb_pending_result *out_result) {
	return sparcdb_pending_prepared_internal(prepared_statement, out_result, true);
}

void sparcdb_destroy_pending(sparcdb_pending_result *pending_result) {
	if (!pending_result || !*pending_result) {
		return;
	}
	auto wrapper = reinterpret_cast<PendingStatementWrapper *>(*pending_result);
	if (wrapper->statement) {
		wrapper->statement->Close();
	}
	delete wrapper;
	*pending_result = nullptr;
}

const char *sparcdb_pending_error(sparcdb_pending_result pending_result) {
	if (!pending_result) {
		return nullptr;
	}
	auto wrapper = reinterpret_cast<PendingStatementWrapper *>(pending_result);
	if (!wrapper->statement) {
		return nullptr;
	}
	return wrapper->statement->GetError().c_str();
}

sparcdb_pending_state sparcdb_pending_execute_check_state(sparcdb_pending_result pending_result) {
	if (!pending_result) {
		return SPARCDB_PENDING_ERROR;
	}
	auto wrapper = reinterpret_cast<PendingStatementWrapper *>(pending_result);
	if (!wrapper->statement) {
		return SPARCDB_PENDING_ERROR;
	}
	if (wrapper->statement->HasError()) {
		return SPARCDB_PENDING_ERROR;
	}
	PendingExecutionResult return_value;
	try {
		return_value = wrapper->statement->CheckPulse();
	} catch (std::exception &ex) {
		wrapper->statement->SetError(sparcdb::ErrorData(ex));
		return SPARCDB_PENDING_ERROR;
	}
	switch (return_value) {
	case PendingExecutionResult::BLOCKED:
	case PendingExecutionResult::RESULT_READY:
		return SPARCDB_PENDING_RESULT_READY;
	case PendingExecutionResult::NO_TASKS_AVAILABLE:
		return SPARCDB_PENDING_NO_TASKS_AVAILABLE;
	case PendingExecutionResult::RESULT_NOT_READY:
		return SPARCDB_PENDING_RESULT_NOT_READY;
	default:
		return SPARCDB_PENDING_ERROR;
	}
}

sparcdb_pending_state sparcdb_pending_execute_task(sparcdb_pending_result pending_result) {
	if (!pending_result) {
		return SPARCDB_PENDING_ERROR;
	}
	auto wrapper = reinterpret_cast<PendingStatementWrapper *>(pending_result);
	if (!wrapper->statement) {
		return SPARCDB_PENDING_ERROR;
	}
	if (wrapper->statement->HasError()) {
		return SPARCDB_PENDING_ERROR;
	}
	PendingExecutionResult return_value;
	try {
		return_value = wrapper->statement->ExecuteTask();
	} catch (std::exception &ex) {
		wrapper->statement->SetError(sparcdb::ErrorData(ex));
		return SPARCDB_PENDING_ERROR;
	}
	switch (return_value) {
	case PendingExecutionResult::EXECUTION_FINISHED:
	case PendingExecutionResult::RESULT_READY:
		return SPARCDB_PENDING_RESULT_READY;
	case PendingExecutionResult::BLOCKED:
	case PendingExecutionResult::NO_TASKS_AVAILABLE:
		return SPARCDB_PENDING_NO_TASKS_AVAILABLE;
	case PendingExecutionResult::RESULT_NOT_READY:
		return SPARCDB_PENDING_RESULT_NOT_READY;
	default:
		return SPARCDB_PENDING_ERROR;
	}
}

bool sparcdb_pending_execution_is_finished(sparcdb_pending_state pending_state) {
	switch (pending_state) {
	case SPARCDB_PENDING_RESULT_READY:
		return PendingQueryResult::IsResultReady(PendingExecutionResult::RESULT_READY);
	case SPARCDB_PENDING_NO_TASKS_AVAILABLE:
		return PendingQueryResult::IsResultReady(PendingExecutionResult::NO_TASKS_AVAILABLE);
	case SPARCDB_PENDING_RESULT_NOT_READY:
		return PendingQueryResult::IsResultReady(PendingExecutionResult::RESULT_NOT_READY);
	case SPARCDB_PENDING_ERROR:
		return PendingQueryResult::IsResultReady(PendingExecutionResult::EXECUTION_ERROR);
	default:
		return PendingQueryResult::IsResultReady(PendingExecutionResult::EXECUTION_ERROR);
	}
}

sparcdb_state sparcdb_execute_pending(sparcdb_pending_result pending_result, sparcdb_result *out_result) {
	if (!pending_result || !out_result) {
		return SparcDBError;
	}
	memset(out_result, 0, sizeof(sparcdb_result));
	auto wrapper = reinterpret_cast<PendingStatementWrapper *>(pending_result);
	if (!wrapper->statement) {
		return SparcDBError;
	}

	sparcdb::unique_ptr<sparcdb::QueryResult> result;
	try {
		result = wrapper->statement->Execute();
	} catch (std::exception &ex) {
		sparcdb::ErrorData error(ex);
		result = sparcdb::make_uniq<sparcdb::MaterializedQueryResult>(std::move(error));
	}

	wrapper->statement.reset();
	return SparcDBTranslateResult(std::move(result), out_result);
}
