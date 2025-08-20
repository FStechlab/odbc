#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/types/timestamp.hpp"
#include "sparcdb/common/allocator.hpp"

sparcdb_data_chunk sparcdb_stream_fetch_chunk(sparcdb_result result) {
	if (!result.internal_data) {
		return nullptr;
	}
	auto &result_data = *((sparcdb::SparcDBResultData *)result.internal_data);
	if (result_data.result->type != sparcdb::QueryResultType::STREAM_RESULT) {
		// We can only fetch from a StreamQueryResult
		return nullptr;
	}
	return sparcdb_fetch_chunk(result);
}

sparcdb_data_chunk sparcdb_fetch_chunk(sparcdb_result result) {
	if (!result.internal_data) {
		return nullptr;
	}
	auto &result_data = *((sparcdb::SparcDBResultData *)result.internal_data);
	if (result_data.result_set_type == sparcdb::CAPIResultSetType::CAPI_RESULT_TYPE_DEPRECATED) {
		return nullptr;
	}
	result_data.result_set_type = sparcdb::CAPIResultSetType::CAPI_RESULT_TYPE_STREAMING;
	auto &result_instance = (sparcdb::QueryResult &)*result_data.result;
	// FetchRaw ? Do we care about flattening them?
	try {
		auto chunk = result_instance.Fetch();
		return reinterpret_cast<sparcdb_data_chunk>(chunk.release());
	} catch (std::exception &e) {
		return nullptr;
	}
}
